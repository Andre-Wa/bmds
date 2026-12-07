/**
 * @file      touch.cpp
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * The Goodix GT911 touch controller as a pointer (devplan/input.md §5a).
 */

#include <cstdint>
#include <initializer_list>
#include <utility>
#include <driver/gpio.h>
#include <bmds/board.h>
#include <bmds/i2cbus.h>
#include <bmds/input.h>
#include <bmds/inputevent.h>
#include <bmds/io.h>
#include <bmds/log.h>
#include <bmds/staticobject.h>
#include <bmds/string.h>
#include <bmds/sysconf.h>
#include <bmds/system.h>
#include <bmds/task.h>
#include <bmds/touch.h>
#include <bmds/touchpad.h>

BMDS_NAMESPACE_BEGIN

namespace {

        constexpr unsigned TimeoutMs = 20;
        constexpr unsigned PollMs = 10;        // the controller reports about every 10 ms
        constexpr unsigned TaskPriority = 5;
        constexpr size_t   TaskStack = 3072;

        // The GT911's registers (16-bit addresses, big-endian on the bus).
        constexpr uint16_t RegProduct = 0x8140; // "911", a text
        constexpr uint16_t RegConfigX = 0x8048; // the configured range: x (2 bytes, little-endian), y (2)
        constexpr uint16_t RegStatus = 0x814E;  // bit 7: a report is ready; bits 0 to 3: how many points
        constexpr uint16_t RegPoint = 0x814F;   // the first point: id, x (2), y (2), size (2), spare

        constexpr uint8_t DefaultAddress = 0x5D; // INT low at reset (the other: 0x14)

        // How the touch screen moves the pointer (the Settings app's Keyboard & Gamepads page).
        BMDS_SYSCONF(inputTouchMode, "input/touch/mode", Config::Type::Enum, "direct",
                     "The touch screen's pointer: where the finger is (direct), or a trackpad", 0, 0, "direct|trackpad",
                     nullptr)
        BMDS_SYSCONF(inputTouchSpeed, "input/touch/speed", Config::Type::Int, "100",
                     "Trackpad: the pointer's travel per travel of the finger, in percent", 25, 400, nullptr, nullptr)
        BMDS_SYSCONF(inputTouchAcceleration, "input/touch/acceleration", Config::Type::Bool, "false",
                     "Trackpad: a fast finger moves the pointer farther", 0, 0, nullptr, nullptr)
        BMDS_SYSCONF(inputTouchNaturalScroll, "input/touch/natural-scroll", Config::Type::Bool, "true",
                     "Trackpad: two fingers scroll the content along with them", 0, 0, nullptr, nullptr)

        BMDS_SYSCONF(inputTouchTapDrag, "input/touch/tap-drag", Config::Type::Int, "300",
                     "Trackpad: a tap's press is kept this long (ms), for a touch to drag with it; 0: a tap is a click at once",
                     0, 1000, nullptr, nullptr)

        constinit StaticObject<IoClaim>          pins;
        constinit StaticObject<SysConf::Watcher> watcher;
        constinit Task                           task;
        constinit TouchPad                       touchPad;

        I2cDevice *device = nullptr;
        uint32_t   rangeX = 0; // the controller's coordinates
        uint32_t   rangeY = 0;
        uint32_t   screenX = 0; // the screen's pixels
        uint32_t   screenY = 0;
        bool       swapXy = false;
        bool       invertX = false;
        bool       invertY = false;

        Error readRegister(uint16_t reg, uint8_t *data, size_t bytes) {
                const uint8_t out[2] = {static_cast<uint8_t>(reg >> 8), static_cast<uint8_t>(reg)};
                return device->writeRead(ByteSpan(out, 2), WritableByteSpan(data, bytes), TimeoutMs);
        }

        Error writeRegister(uint16_t reg, uint8_t value) {
                const uint8_t out[3] = {static_cast<uint8_t>(reg >> 8), static_cast<uint8_t>(reg), value};
                return device->write(ByteSpan(out, 3), TimeoutMs);
        }

        int levelOf(const GpioLine &line, bool asserted) {
                return (line.activeLow ? !asserted : asserted) ? 1 : 0;
        }

        // The controller's reset, with INT low: it then answers at DefaultAddress. Leaves INT an input.
        Error resetController(const BoardTouch &t) {
                gpio_config_t outputs = {};
                outputs.pin_bit_mask = gpioMask(t.reset.gpio) | gpioMask(t.irq.gpio);
                outputs.mode = GPIO_MODE_OUTPUT;
                (void)gpio_set_level(static_cast<gpio_num_t>(t.irq.gpio), 0);
                (void)gpio_set_level(static_cast<gpio_num_t>(t.reset.gpio), levelOf(t.reset, true));
                if (gpio_config(&outputs) != ESP_OK) return Error::IoError;
                Task::sleep(10);
                (void)gpio_set_level(static_cast<gpio_num_t>(t.reset.gpio), levelOf(t.reset, false));
                Task::sleep(55); // INT held low for the address's sake, then the start-up
                gpio_config_t input = {};
                input.pin_bit_mask = gpioMask(t.irq.gpio);
                input.mode = GPIO_MODE_INPUT;
                if (gpio_config(&input) != ESP_OK) return Error::IoError;
                Task::sleep(50);
                return Error::Ok;
        }

        void emit(void *, const PointerEvent &event) {
                Input::pointer(event);
                return;
        }

        // The settings, read at boot and when one changes.
        void loadSettings(void *) {
                TouchPad::Settings s;
                String             mode;
                if (SysConf::get("input/touch/mode", mode).isOk()) s.trackpad = mode.view() == StringView("trackpad");
                if (const Result<int32_t> speed = SysConf::getInt("input/touch/speed"); speed.isOk() && speed.value() > 0)
                        s.speedPercent = static_cast<uint16_t>(speed.value());
                if (const Result<int32_t> w = SysConf::getInt("input/touch/tap-drag"); w.isOk() && w.value() >= 0)
                        s.tapDragMs = static_cast<uint16_t>(w.value());
                if (const Result<bool> a = SysConf::getBool("input/touch/acceleration"); a.isOk()) s.accelerate = a.value();
                if (const Result<bool> n = SysConf::getBool("input/touch/natural-scroll"); n.isOk()) s.naturalScroll = n.value();
                touchPad.setSettings(s);
                return;
        }

        // The controller's point in the screen's pixels: swapped, inverted, scaled.
        void toScreen(uint32_t x, uint32_t y, int32_t &sx, int32_t &sy) {
                uint32_t rx = rangeX, ry = rangeY, w = screenX, h = screenY;
                if (swapXy) {
                        std::swap(x, y);
                        std::swap(rx, ry);
                }
                if (x >= rx) x = rx - 1;
                if (y >= ry) y = ry - 1;
                if (invertX) x = rx - 1 - x;
                if (invertY) y = ry - 1 - y;
                // The ends of the controller's range land on the screen's edge pixels.
                sx = static_cast<int32_t>(rx > 1 ? x * (w - 1) / (rx - 1) : 0);
                sy = static_cast<int32_t>(ry > 1 ? y * (h - 1) / (ry - 1) : 0);
                return;
        }

        void entry(void *) {
                uint32_t reported = 0; // contacts ignored as jumps, logged as they come (the first few)
                for (;;) {
                        Task::sleep(PollMs);
                        const auto now = static_cast<uint32_t>(System::uptimeUs() / 1000);
                        touchPad.tick(now, emit, nullptr); // a tap's press is let go when its time is up
                        uint8_t status = 0;
                        if (readRegister(RegStatus, &status, 1).isError() || (status & 0x80) == 0) continue;
                        const unsigned points = status & 0x0F;
                        uint8_t        point[16] = {};
                        // The first two points (the pad uses no more).
                        const size_t   wanted = points >= 2 ? 16 : 8;
                        const bool     ok = points == 0 || (points <= 5 && readRegister(RegPoint, point, wanted).isOk());
                        (void)writeRegister(RegStatus, 0); // read: the next report may come
                        if (!ok) continue;
                        TouchPad::Frame frame;
                        frame.ms = now;
                        frame.count = static_cast<uint8_t>(points);
                        for (unsigned i = 0; i < 2 && i < points; ++i) {
                                const uint8_t *q = point + 8 * i; // id, x (2), y (2), size (2), spare
                                toScreen(static_cast<uint32_t>(q[1] | q[2] << 8), static_cast<uint32_t>(q[3] | q[4] << 8),
                                         frame.contact[i].x, frame.contact[i].y);
                        }
                        touchPad.frame(frame, emit, nullptr);
                        if (touchPad.rejected() != reported) {
                                reported = touchPad.rejected();
                                if (reported <= 16)
                                        bmdsInfo("Touch: a contact at %ld,%ld ignored as a jump", long(touchPad.lastRejected().x),
                                                 long(touchPad.lastRejected().y));
                        }
                }
        }

} // namespace

Error Touch::init() {
        const BoardTouch   &t = board().touch;
        const BoardDisplay &d = board().display;
        if (t.controller != BoardTouchController::Gt911) return Error::Ok;
        I2cBus *bus = I2cBus::bus(static_cast<size_t>(t.i2c));
        if (bus == nullptr || d.hRes == 0 || d.vRes == 0) return Error::NotSupported;
        {
                const IoUse uses[] = {{Io::pad(t.reset.gpio), "touch reset"}, {Io::pad(t.irq.gpio), "touch interrupt"}};
                IoResource  blocked = NoIoResource;
                auto [claim, err] = Io::claim("touch", uses, 0, &blocked);
                if (err.isError()) {
                        char why[96];
                        (void)Io::busyText(blocked, why, sizeof(why));
                        bmdsErr("touch: can't claim its pins: %s %s", err.desc(), why);
                        return err;
                }
                pins.create(std::move(claim));
        }
        // Answering already (power-on reset left it at its address), else reset it into the default one.
        uint8_t address = 0;
        for (const uint8_t candidate : {DefaultAddress, t.i2cAddr, t.i2cAddrAlt}) {
                if (candidate != 0 && bus->probe(candidate, TimeoutMs).isOk()) {
                        address = candidate;
                        break;
                }
        }
        if (address == 0 && t.reset.isValid() && t.irq.isValid()) {
                const Error err = resetController(t);
                if (err.isError()) return err;
                if (bus->probe(DefaultAddress, TimeoutMs).isOk()) address = DefaultAddress;
        }
        if (address == 0) {
                bmdsErr("touch: the GT911 doesn't answer");
                return Error::NotFound;
        }
        auto [dev, derr] = bus->device(address, 0, TimeoutMs);
        if (derr.isError()) return derr;
        device = dev;
        uint8_t product[4] = {};
        uint8_t range[4] = {};
        if (readRegister(RegProduct, product, sizeof(product)).isError() ||
            readRegister(RegConfigX, range, sizeof(range)).isError()) {
                bmdsErr("touch: the GT911 at 0x%02x doesn't read", unsigned(address));
                return Error::IoError;
        }
        rangeX = static_cast<uint32_t>(range[0] | range[1] << 8);
        rangeY = static_cast<uint32_t>(range[2] | range[3] << 8);
        if (rangeX == 0 || rangeY == 0) { // no configuration there: the panel's own size
                rangeX = d.hRes;
                rangeY = d.vRes;
        }
        swapXy = t.swapXy;
        invertX = t.invertX;
        invertY = t.invertY;
        screenX = swapXy ? d.vRes : d.hRes;
        screenY = swapXy ? d.hRes : d.vRes;
        (void)writeRegister(RegStatus, 0); // a report left from before
        loadSettings(nullptr);
        watcher.create();
        (void)watcher->start("input/touch", loadSettings, nullptr);
        Task::Config tc;
        tc.name = "touch";
        tc.priority = TaskPriority;
        tc.stackBytes = TaskStack;
        const Error err = task.start(tc, entry, nullptr);
        if (err.isError()) return err;
        bmdsInfo("Touch: GT911 \"%c%c%c\" at 0x%02x, %lux%lu", product[0], product[1], product[2], unsigned(address),
                 static_cast<unsigned long>(rangeX), static_cast<unsigned long>(rangeY));
        return Error::Ok;
}

BMDS_NAMESPACE_END
