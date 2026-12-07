/**
 * @file      touchpad.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <bmds/config.h>
#include <bmds/inputevent.h>

BMDS_NAMESPACE_BEGIN

/**
 * @brief The pointer events a touch screen makes, from its contacts (devplan/input.md §5a).
 *
 * Two modes, chosen by `Settings::trackpad` and kept for as long as a touch lasts:
 *  - Direct: the first contact is where the pointer is (absolute events); the left button is down
 *    while it stays.
 *  - Trackpad: the screen moves the pointer. One finger dragging moves it; a short touch presses
 *    the left button and keeps it down for `Settings::tapDragMs`, so that a touch within that time
 *    which moves drags with the same press (a second press would be a double click), and one let go
 *    at once clicks again (a double click); else the button is let go when the time is up (a click).
 *    With the time 0 a tap is a click at once and there is no tap and drag. Two fingers dragging up
 *    and down scroll; a short touch of two is a right click. More than two fingers do nothing.
 *
 * No hardware, no tasks: the driver gives it `Frame`s and takes the events.
 *
 * @par Thread Safety
 * `frame()` from one task only; `setSettings()` from any task (it takes effect at the next touch).
 */
class TouchPad {
        public:
                /** @brief One contact, in the screen's pixels. */
                struct Contact {
                                int32_t x = 0;
                                int32_t y = 0;
                };

                /** @brief The panel's state at one poll. */
                struct Frame {
                                uint32_t ms = 0;        ///< When (any steady millisecond clock).
                                uint8_t  count = 0;     ///< Fingers down (0: the last one is up).
                                Contact  contact[2];    ///< The first two.
                };

                /** @brief What the user chose. */
                struct Settings {
                                bool     trackpad = false;      ///< Trackpad mode (else direct).
                                bool     accelerate = false;    ///< A fast finger moves the pointer farther.
                                bool     naturalScroll = true;  ///< The content follows the fingers.
                                uint16_t speedPercent = 100;    ///< Pointer travel per finger travel, in percent.
                                uint16_t tapDragMs = 300;       ///< How long a tap's press is kept for a drag (0: none).
                };

                /** @brief Where an event goes. */
                using Emit = void (*)(void *arg, const PointerEvent &event);

                /** @brief Pixels of finger travel that are still a tap. */
                static constexpr int32_t TapSlop = 12;

                /** @brief The longest touch that is a tap, in milliseconds. */
                static constexpr uint32_t TapMs = 250;

                /**
                 * @brief Pixels between two polls that no finger makes (16000 pixels a second at the
                 *        controller's 10 ms): a contact that far is a bad reading, and is ignored.
                 */
                static constexpr int32_t JumpPx = 160;

                /** @brief Pixels two fingers travel for one step of the wheel. */
                static constexpr int32_t ScrollStep = 24;

                /** @brief Pixels two fingers travel before it is a scroll, not a tap. */
                static constexpr int32_t ScrollSlop = 10;

                /** @brief Sets the settings, for the next touch. Any task. */
                void setSettings(const Settings &settings);

                /** @brief Takes one poll's state; calls @p emit for each event it makes. */
                void frame(const Frame &frame, Emit emit, void *arg);

                /**
                 * @brief The time @p ms has come: lets go of a tap's button once its time is up. Call it
                 *        at every poll, also when the panel has nothing new.
                 */
                void tick(uint32_t ms, Emit emit, void *arg);

                /** @brief How many contacts were ignored as jumps (bad readings) so far. */
                uint32_t rejected() const { return _rejected; }

                /** @brief The last contact ignored as a jump. */
                Contact lastRejected() const { return _rejectedAt; }

        private:
                void begin(const Frame &frame, Emit emit, void *arg);
                void end(const Frame &frame, Emit emit, void *arg);
                void direct(const Frame &frame, Emit emit, void *arg);
                void trackpad(const Frame &frame, Emit emit, void *arg);
                void move(int32_t dx, int32_t dy, Emit emit, void *arg);
                void button(uint8_t buttons, Emit emit, void *arg);
                void click(uint8_t button, Emit emit, void *arg);
                bool plausible(int32_t x, int32_t y, int32_t fromX, int32_t fromY);

                std::atomic<uint32_t> _settings{pack(Settings())};
                std::atomic<uint32_t> _tapDragSetting{300};

                static constexpr uint32_t pack(const Settings &s) {
                        return (s.trackpad ? 1u : 0u) | (s.accelerate ? 2u : 0u) | (s.naturalScroll ? 4u : 0u) |
                               (uint32_t(s.speedPercent) << 16);
                }

                // The touch's copy of the settings.
                bool    _trackpad = false;
                bool    _accelerate = false;
                bool    _natural = true;
                int32_t _gain = 256; // pointer travel per finger travel, in 256ths
                uint32_t _tapDragMs = 300;

                bool     _active = false; // a touch is going on
                uint32_t _startMs = 0;
                int32_t  _startX = 0, _startY = 0;
                uint8_t  _maxFingers = 0;
                bool     _moved = false;    // one finger went past the tap slop
                bool     _scrolled = false; // two fingers went past the scroll slop
                int32_t  _lastX = 0, _lastY = 0;
                bool     _twoStarted = false;
                int32_t  _twoStartX = 0, _twoStartY = 0, _twoX = 0, _twoY = 0;
                int32_t  _scrollAcc = 0;
                int32_t  _remX = 0, _remY = 0; // the pointer's travel not yet whole pixels, in 256ths
                uint8_t  _held = 0;            // the buttons down
                bool     _tapHeld = false;     // the last touch was a tap: its press is kept, for a drag
                uint32_t _tapMs = 0;           // when it ended
                bool     _dragTouch = false;   // this touch is the one that may drag with that press
                bool     _directDown = false;
                int32_t  _directX = 0, _directY = 0;
                bool     _jumpPending = false; // a contact far from the last one, waiting for a second to agree
                Contact  _jump;
                uint32_t _rejected = 0;
                Contact  _rejectedAt;
};

BMDS_NAMESPACE_END
