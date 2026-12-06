/**
 * @file      touch.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#pragma once

#include <bmds/config.h>
#include <bmds/error.h>

BMDS_NAMESPACE_BEGIN

/**
 * @brief The board's capacitive touch panel as a pointer (devplan/input.md §5a).
 *
 * A touch is a pointer that is where the finger is, the left button down while it stays: a tap
 * is a click, a drag moves a window. One finger (the first point the controller reports). The
 * events are absolute positions in the screen's pixels (`PointerEvent::absolute`); the window
 * manager moves its pointer to them.
 *
 * Supports the Goodix GT911 (`BoardTouchController::Gt911`) on the board's I²C bus, polled.
 *
 * @par Thread Safety
 * `init()` once, at boot.
 */
class Touch {
        public:
                /**
                 * @brief Boot stage: starts the touch panel's task if the board has one.
                 * @return `Ok` (also if the board has no touch panel), or the pins' claim's, the
                 *         bus's or the task's error; `NotFound` if the controller doesn't answer.
                 * @blocking About 200 ms (the controller's reset).
                 */
                static Error init();
};

BMDS_NAMESPACE_END
