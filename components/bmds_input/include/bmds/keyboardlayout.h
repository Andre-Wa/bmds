/**
 * @file      keyboardlayout.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 */

#pragma once

#include <cstdint>
#include <bmds/config.h>
#include <bmds/span.h>

BMDS_NAMESPACE_BEGIN

/**
 * @brief Where a keyboard that isn't a boot keyboard puts its keys, from its HID report
 *        descriptor (devplan/input.md §5a).
 *
 * Firmware like KMK, QMK and CircuitPython makes one HID interface of protocol "none" that holds
 * a keyboard, a mouse and a consumer-control collection, each with its own report ID. Only the
 * standard keyboard report is recognised: eight modifier bits, a reserved byte and an array of
 * keys (the boot layout, after the report ID). A keyboard that reports its keys as a bitmap isn't.
 *
 * @par Thread Safety
 * Immutable once parsed.
 */
class KeyboardLayout {
        public:
                /** @brief Returns the layout of the first keyboard collection of @p descriptor (invalid if none). */
                static KeyboardLayout parse(Span<const uint8_t> descriptor);

                /** @brief Returns true if @p descriptor has a keyboard in the boot layout. */
                bool isValid() const { return _valid; }

                /** @brief Returns the keyboard's report ID (0: the device numbers no reports). */
                uint8_t reportId() const { return _reportId; }

        private:
                struct Builder;
                bool    _valid = false;
                uint8_t _reportId = 0;
};

BMDS_NAMESPACE_END
