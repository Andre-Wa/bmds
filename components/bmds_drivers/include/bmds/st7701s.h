/**
 * @file      st7701s.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#pragma once

#include <bmds/edid.h>
#include <bmds/error.h>
#include <bmds/scanout.h>

BMDS_NAMESPACE_BEGIN

/**
 * @brief The Sitronix ST7701S panel on the MIPI-DSI link, without a bridge chip: its reset, its
 *        initialisation over DCS, and its backlight.
 *
 * The panel the board has (`BoardDisplayBridge::St7701s`) is native 480x800 (portrait). Its
 * init sequence is the board vendor's, as run by p4da-v2 on the GUITION JC4880P443C. The
 * scanout sends the pixels (`Scanout`); this sets the panel up before they start.
 *
 * @par Thread Safety
 * From one task at a time (the display's).
 */
class St7701s {
        public:
                /** @brief The panel's own video mode: 480x800, about 60 Hz at 32 MHz. */
                static VideoTiming timing();

                /**
                 * @brief `Scanout::Config::onLinkUp` for the panel: claims its pins, resets it and
                 *        sends the init sequence (sleep out, display on) over the DSI link.
                 * @param arg Unused.
                 * @param scanout The scanout, its link up, the video not yet started.
                 * @return `Ok`, or the claim's or GPIO's error.
                 * @blocking About 300 ms (the panel's reset and wake-up times).
                 */
                static Error init(void *arg, Scanout &scanout);

                /**
                 * @brief Turns the backlight on or off (the board's `display.backlight` GPIO).
                 * @return `Ok`, `NotSupported` (the board has none) or the GPIO's error.
                 */
                static Error setBacklight(bool on);
};

BMDS_NAMESPACE_END
