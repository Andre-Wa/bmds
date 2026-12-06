/**
 * @file      keyboardlayout.cpp
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * A keyboard's layout from its HID report descriptor (devplan/input.md §5a).
 */

#include <bmds/hiddescriptor.h>
#include <bmds/keyboardlayout.h>

BMDS_NAMESPACE_BEGIN

namespace {

        // Usages, page in the high half.
        constexpr uint32_t GenericDesktop = 0x01;
        constexpr uint32_t KeyboardPage = 0x07;
        constexpr uint32_t Keyboard = GenericDesktop << 16 | 0x06;
        constexpr uint32_t LeftControl = KeyboardPage << 16 | 0xE0;
        constexpr uint32_t RightGui = KeyboardPage << 16 | 0xE7;

} // namespace

// The first keyboard collection's inputs, of the report ID its first input has.
struct KeyboardLayout::Builder {
                KeyboardLayout layout;
                int            collection = -1; // the keyboard's, once found
                bool           seen = false;
                uint8_t        modifiers = 0; // the modifier bits found at their place in the report
                bool           keys = false;  // an array of keys at the byte after the reserved one

                static void visit(void *arg, const HidDescriptor::Element &e) {
                        auto &b = *static_cast<Builder *>(arg);
                        if (e.application != Keyboard) return;
                        if (b.collection < 0) b.collection = e.collection;
                        if (e.collection != b.collection) return;
                        if (b.seen && e.reportId != b.layout._reportId) return; // the keyboard's ID only
                        if (!b.seen) {
                                b.seen = true;
                                b.layout._reportId = e.reportId;
                        }
                        const bool variable = (e.flags & HidDescriptor::Variable) != 0;
                        if (variable && e.size == 1 && e.usage >= LeftControl && e.usage <= RightGui) {
                                const uint32_t bit = e.usage - LeftControl;
                                if (e.offset == bit) b.modifiers = static_cast<uint8_t>(b.modifiers | (1u << bit));
                        } else if (!variable && e.size == 8 && e.offset == 16 && (e.usage >> 16) == KeyboardPage) {
                                b.keys = true; // the first of the keys
                        }
                        return;
                }
};

KeyboardLayout KeyboardLayout::parse(Span<const uint8_t> descriptor) {
        Builder b;
        HidDescriptor::parse(descriptor, Builder::visit, &b);
        if (b.modifiers != 0xFF || !b.keys) return KeyboardLayout();
        b.layout._valid = true;
        return b.layout;
}

BMDS_NAMESPACE_END
