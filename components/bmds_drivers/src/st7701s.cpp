/**
 * @file      st7701s.cpp
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#include <cstddef>
#include <cstdint>
#include <utility>
#include <driver/gpio.h>
#include <bmds/board.h>
#include <bmds/io.h>
#include <bmds/log.h>
#include <bmds/st7701s.h>
#include <bmds/staticobject.h>
#include <bmds/task.h>

BMDS_NAMESPACE_BEGIN

namespace {

        // The panel's reset line and backlight, held while the display is.
        constinit StaticObject<IoClaim> pins;

        struct InitCommand {
                        uint8_t        command;
                        const uint8_t *data;
                        uint8_t        bytes;
                        uint16_t       delayMs; // after it
        };

        // Selects the command set the next commands are in (ST7701S: 0xFF, "77 01 00 00 <page>").
        constexpr uint8_t Page13[] = {0x77, 0x01, 0x00, 0x00, 0x13};
        constexpr uint8_t Page10[] = {0x77, 0x01, 0x00, 0x00, 0x10};
        constexpr uint8_t Page11[] = {0x77, 0x01, 0x00, 0x00, 0x11};
        constexpr uint8_t Page00[] = {0x77, 0x01, 0x00, 0x00, 0x00};

        constexpr uint8_t Ef13[] = {0x08};
        constexpr uint8_t C010[] = {0x63, 0x00};
        constexpr uint8_t C110[] = {0x0D, 0x02};
        constexpr uint8_t C210[] = {0x10, 0x08};
        constexpr uint8_t Cc10[] = {0x10};
        constexpr uint8_t B010[] = {0x80, 0x09, 0x53, 0x0C, 0xD0, 0x07, 0x0C, 0x09,
                                    0x09, 0x28, 0x06, 0xD4, 0x13, 0x69, 0x2B, 0x71};
        constexpr uint8_t B110[] = {0x80, 0x94, 0x5A, 0x10, 0xD3, 0x06, 0x0A, 0x08,
                                    0x08, 0x25, 0x03, 0xD3, 0x12, 0x66, 0x6A, 0x0D};
        constexpr uint8_t B011[] = {0x5D};
        constexpr uint8_t B111[] = {0x58};
        constexpr uint8_t B211[] = {0x87};
        constexpr uint8_t B311[] = {0x80};
        constexpr uint8_t B511[] = {0x4E};
        constexpr uint8_t B711[] = {0x85};
        constexpr uint8_t B811[] = {0x21};
        constexpr uint8_t B911[] = {0x10, 0x1F};
        constexpr uint8_t Bb11[] = {0x03};
        constexpr uint8_t Bc11[] = {0x00};
        constexpr uint8_t C111[] = {0x78};
        constexpr uint8_t C211[] = {0x78};
        constexpr uint8_t D011[] = {0x88};
        constexpr uint8_t E0[] = {0x00, 0x3A, 0x02};
        constexpr uint8_t E1[] = {0x04, 0xA0, 0x00, 0xA0, 0x05, 0xA0, 0x00, 0xA0, 0x00, 0x40, 0x40};
        constexpr uint8_t E2[] = {0x30, 0x00, 0x40, 0x40, 0x32, 0xA0, 0x00, 0xA0, 0x00, 0xA0, 0x00, 0xA0, 0x00};
        constexpr uint8_t E3[] = {0x00, 0x00, 0x33, 0x33};
        constexpr uint8_t E4[] = {0x44, 0x44};
        constexpr uint8_t E5[] = {0x09, 0x2E, 0xA0, 0xA0, 0x0B, 0x30, 0xA0, 0xA0,
                                  0x05, 0x2A, 0xA0, 0xA0, 0x07, 0x2C, 0xA0, 0xA0};
        constexpr uint8_t E6[] = {0x00, 0x00, 0x33, 0x33};
        constexpr uint8_t E7[] = {0x44, 0x44};
        constexpr uint8_t E8[] = {0x08, 0x2D, 0xA0, 0xA0, 0x0A, 0x2F, 0xA0, 0xA0,
                                  0x04, 0x29, 0xA0, 0xA0, 0x06, 0x2B, 0xA0, 0xA0};
        constexpr uint8_t Eb[] = {0x00, 0x00, 0x4E, 0x4E, 0x00, 0x00, 0x00};
        constexpr uint8_t Ec[] = {0x08, 0x01};
        constexpr uint8_t Ed[] = {0xB0, 0x2B, 0x98, 0xA4, 0x56, 0x7F, 0xFF, 0xFF,
                                  0xFF, 0xFF, 0xF7, 0x65, 0x4A, 0x89, 0xB2, 0x0B};
        constexpr uint8_t Ef11[] = {0x08, 0x08, 0x08, 0x45, 0x3F, 0x54};
        constexpr uint8_t Zero[] = {0x00};

        // The vendor's sequence for this board's panel (the GUITION JC4880P433C BSP, Apache-2.0,
        // as run by p4da-v2), from the command set page selection on. The display-on command
        // (0x29) ends it; the host's video starts after.
        constexpr InitCommand Sequence[] = {
                {0xFF, Page13, sizeof(Page13), 0},
                {0xEF, Ef13, sizeof(Ef13), 0},
                {0xFF, Page10, sizeof(Page10), 0},
                {0xC0, C010, sizeof(C010), 0},
                {0xC1, C110, sizeof(C110), 0},
                {0xC2, C210, sizeof(C210), 0},
                {0xCC, Cc10, sizeof(Cc10), 0},
                {0xB0, B010, sizeof(B010), 0},
                {0xB1, B110, sizeof(B110), 0},
                {0xFF, Page11, sizeof(Page11), 0},
                {0xB0, B011, sizeof(B011), 0},
                {0xB1, B111, sizeof(B111), 0},
                {0xB2, B211, sizeof(B211), 0},
                {0xB3, B311, sizeof(B311), 0},
                {0xB5, B511, sizeof(B511), 0},
                {0xB7, B711, sizeof(B711), 0},
                {0xB8, B811, sizeof(B811), 0},
                {0xB9, B911, sizeof(B911), 0},
                {0xBB, Bb11, sizeof(Bb11), 0},
                {0xBC, Bc11, sizeof(Bc11), 0},
                {0xC1, C111, sizeof(C111), 0},
                {0xC2, C211, sizeof(C211), 0},
                {0xD0, D011, sizeof(D011), 0},
                {0xE0, E0, sizeof(E0), 0},
                {0xE1, E1, sizeof(E1), 0},
                {0xE2, E2, sizeof(E2), 0},
                {0xE3, E3, sizeof(E3), 0},
                {0xE4, E4, sizeof(E4), 0},
                {0xE5, E5, sizeof(E5), 0},
                {0xE6, E6, sizeof(E6), 0},
                {0xE7, E7, sizeof(E7), 0},
                {0xE8, E8, sizeof(E8), 0},
                {0xEB, Eb, sizeof(Eb), 0},
                {0xEC, Ec, sizeof(Ec), 0},
                {0xED, Ed, sizeof(Ed), 0},
                {0xEF, Ef11, sizeof(Ef11), 0},
                {0xFF, Page00, sizeof(Page00), 0},
                {0x11, Zero, sizeof(Zero), 120}, // sleep out
                {0x29, Zero, sizeof(Zero), 20},  // display on
        };

        constexpr uint8_t Madctl = 0x36; // memory access: RGB order, no flips
        constexpr uint8_t Colmod = 0x3A; // pixel format: 0x77 is 24 bits (RGB888), what the scanout sends

        // Drives @p line to its asserted (@p on) or released level.
        Error drive(const GpioLine &line, bool on) {
                if (!line.isValid()) return Error::NotSupported;
                const bool high = line.activeLow ? !on : on;
                return gpio_set_level(static_cast<gpio_num_t>(line.gpio), high ? 1 : 0) == ESP_OK ? Error::Ok
                                                                                                  : Error::IoError;
        }

        // Makes @p line an output at its released level.
        Error configure(const GpioLine &line) {
                if (!line.isValid()) return Error::Ok;
                const auto    pin = static_cast<gpio_num_t>(line.gpio);
                gpio_config_t io = {};
                io.pin_bit_mask = gpioMask(line.gpio);
                io.mode = GPIO_MODE_OUTPUT;
                (void)gpio_set_level(pin, line.activeLow ? 1 : 0); // released first: no pulse
                return gpio_config(&io) == ESP_OK ? Error::Ok : Error::IoError;
        }

} // namespace

VideoTiming St7701s::timing() {
        // The vendor's porches (12/42/42 and 2/8): the frame is 576 x 926 pixels, so 60.0 Hz at the
        // 32 MHz clock (160 MHz / 5) the DPI clock makes exactly.
        VideoTiming t;
        t.pixelKhz = 32'000;
        t.hActive = 480;
        t.hFront = 42;
        t.hSync = 12;
        t.hBack = 42;
        t.vActive = 800;
        t.vFront = 116;
        t.vSync = 2;
        t.vBack = 8;
        return t;
}

Error St7701s::init(void *arg, Scanout &scanout) {
        (void)arg;
        const BoardDisplay &d = board().display;
        if (!pins.isCreated()) {
                const IoUse uses[] = {{Io::pad(d.reset.gpio), "LCD reset"}, {Io::pad(d.backlight.gpio), "LCD backlight"}};
                IoResource  blocked = NoIoResource;
                auto [claim, err] = Io::claim("lcd", uses, 0, &blocked);
                if (err.isError()) {
                        char why[96];
                        (void)Io::busyText(blocked, why, sizeof(why));
                        bmdsErr("lcd: can't claim its pins: %s %s", err.desc(), why);
                        return err;
                }
                pins.create(std::move(claim));
        }
        Error err = configure(d.reset);
        if (err.isOk()) err = configure(d.backlight); // off until the picture is up
        if (err.isError()) return err;
        // The PHY has had time to settle (the scanout waited for the lanes to stop). Hardware reset.
        Task::sleep(20);
        (void)drive(d.reset, true);
        Task::sleep(10);
        (void)drive(d.reset, false);
        Task::sleep(120); // the controller's start-up: no commands before it
        // The register pages' selection, memory access and pixel format, then the vendor's sequence.
        const uint8_t madctl = 0x00;
        const uint8_t colmod = 0x77;
        err = scanout.dcsWrite(0xFF, Page00, sizeof(Page00));
        if (err.isOk()) err = scanout.dcsWrite(Madctl, &madctl, 1);
        if (err.isOk()) err = scanout.dcsWrite(Colmod, &colmod, 1);
        for (size_t i = 0; err.isOk() && i < sizeof(Sequence) / sizeof(Sequence[0]); ++i) {
                const InitCommand &c = Sequence[i];
                err = scanout.dcsWrite(c.command, c.data, c.bytes);
                if (err.isOk() && c.delayMs != 0) Task::sleep(c.delayMs);
        }
        if (err.isError()) bmdsErr("lcd: the panel's init failed: %s", err.desc());
        return err;
}

Error St7701s::setBacklight(bool on) {
        const BoardDisplay &d = board().display;
        if (!d.backlight.isValid()) return Error::NotSupported;
        if (!pins.isCreated()) return Error::InvalidState; // not initialised: the pin isn't ours yet
        return drive(d.backlight, on);
}

BMDS_NAMESPACE_END
