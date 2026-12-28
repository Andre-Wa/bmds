/**
 * @file      boarddef.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * Board definition: GUITION JC4880P443C_I_W (module JC-ESP32P4-M3): ESP32-P4 (chip v1.3) with an
 * ESP32-C6 radio coprocessor, a 4.3" 480x800 ST7701S MIPI-DSI panel with a GT911 touch controller,
 * a microSD slot, an ES8311 codec with an NS4150 speaker amplifier, and one USB-OTG host port.
 *
 * Source: Andre-Wa/p4da-v2 (docs/HARDWARE.md and components/pda_board/include/board_config.h),
 * whose pin map was verified on this board, and the manufacturer's schematic. Pads marked "not
 * verified" have a net label in the schematic but no function in those notes yet.
 *
 * Differences from the Olimex ESP32-P4-PC this port starts from, that matter to drivers:
 *  - no HDMI bridge: the panel is on the DSI lanes itself (BoardDisplayBridge::St7701s, no driver yet);
 *  - no Ethernet and no USB hub: the OTG port is wired straight to the connector;
 *  - no SD card-detect or card-power pins;
 *  - the speaker amplifier has an enable pin (GPIO11), so the codec's I2S DIN is on GPIO48.
 *
 * Do not include directly; use <bmds/board.h>.
 */

#pragma once

#include <esp_heap_caps.h>

// Included from the end of <bmds/board.h>, after the Board types are defined.

BMDS_NAMESPACE_BEGIN

namespace Detail {

        // Every pad, by GPIO number (devplan/io.md §3.1). Fixed pads are changed only by force; Device
        // pads are claimed by their drivers while they run; Free pads are the user's.
        inline constexpr BoardPin BoardPins[] = {
                {0, BoardPinUse::Free, "", "Not verified (net label GPIO0 in the schematic)"},
                {1, BoardPinUse::Free, "", "Not verified (net label GPIO1 in the schematic)"},
                {2, BoardPinUse::Free, "", "Not verified (net label GPIO2 in the schematic)"},
                {3, BoardPinUse::Device, "Touch reset (GT911 RST)", "p4da-v2 leaves it unused: power-on reset works"},
                {4, BoardPinUse::Free, "Expansion header JP1", "A low-power GPIO"},
                {5, BoardPinUse::Device, "LCD reset", ""},
                {6, BoardPinUse::Free, "Expansion header JP1", "A low-power GPIO"},
                {7, BoardPinUse::Device, "Main I2C SDA", "Touch (GT911) and codec (ES8311)"},
                {8, BoardPinUse::Device, "Main I2C SCL", ""},
                {9, BoardPinUse::Device, "I2S DOUT (codec DSDIN)", ""},
                {10, BoardPinUse::Device, "I2S WS (codec LRCK)", ""},
                {11, BoardPinUse::Device, "Speaker amplifier enable (NS4150)", ""},
                {12, BoardPinUse::Device, "I2S BCLK (codec SCLK)", ""},
                {13, BoardPinUse::Device, "I2S MCLK", ""},
                {14, BoardPinUse::Device, "ESP32-C6 SDIO D0", "SDMMC slot 1"},
                {15, BoardPinUse::Device, "ESP32-C6 SDIO D1", "SDMMC slot 1"},
                {16, BoardPinUse::Device, "ESP32-C6 SDIO D2", "SDMMC slot 1"},
                {17, BoardPinUse::Device, "ESP32-C6 SDIO D3", "SDMMC slot 1"},
                {18, BoardPinUse::Device, "ESP32-C6 SDIO CLK", "SDMMC slot 1"},
                {19, BoardPinUse::Device, "ESP32-C6 SDIO CMD", "SDMMC slot 1"},
                {20, BoardPinUse::Free, "", "Not verified (net label GPIO20 in the schematic)"},
                {21, BoardPinUse::Device, "Touch interrupt (GT911 INT)", "Not an RTC GPIO: no deep-sleep wake"},
                {22, BoardPinUse::Free, "", "Not verified (net label GPIO22 in the schematic)"},
                {23, BoardPinUse::Device, "LCD backlight", "PWM into the boost converter"},
                {24, BoardPinUse::Fixed, "USB-C D- (USB-Serial/JTAG)", "The console"},
                {25, BoardPinUse::Fixed, "USB-C D+ (USB-Serial/JTAG)", "The console"},
                {26, BoardPinUse::Free, "LED / RS-485 TX", "Polarity not verified; BMDS leaves it alone"},
                {27, BoardPinUse::Free, "", "Not verified (net label GPIO27 in the schematic)"},
                {28, BoardPinUse::Free, "", "Not verified (net label GPIO28 in the schematic)"},
                {29, BoardPinUse::Free, "", "Not verified (net label GPIO29 in the schematic)"},
                {30, BoardPinUse::Free, "", "Not verified (net label GPIO30 in the schematic)"},
                {31, BoardPinUse::Free, "", "Not verified (net label GPIO31 in the schematic)"},
                {32, BoardPinUse::Free, "", "Not verified (net label GPIO32 in the schematic)"},
                {33, BoardPinUse::Free, "", "Not verified (net label GPIO33 in the schematic)"},
                {34, BoardPinUse::Free, "", "Not verified (net label GPIO34 in the schematic); a strapping pin"},
                {35, BoardPinUse::Device, "BOOT button", "A strapping pin"},
                {36, BoardPinUse::Free, "", "Not verified (net label GPIO36 in the schematic)"},
                {37, BoardPinUse::Free, "UART0 TX", ""},
                {38, BoardPinUse::Free, "UART0 RX", ""},
                {39, BoardPinUse::Device, "SD D0", "SDMMC slot 0"},
                {40, BoardPinUse::Device, "SD D1", "SDMMC slot 0"},
                {41, BoardPinUse::Device, "SD D2", "SDMMC slot 0"},
                {42, BoardPinUse::Device, "SD D3", "SDMMC slot 0"},
                {43, BoardPinUse::Device, "SD CLK", "SDMMC slot 0"},
                {44, BoardPinUse::Device, "SD CMD", "SDMMC slot 0"},
                {45, BoardPinUse::Free, "", "Not connected (the SD power-enable resistor is not fitted)"},
                {46, BoardPinUse::Free, "", "Not verified (net label GPIO46 in the schematic)"},
                {47, BoardPinUse::Free, "", "Not verified (net label GPIO47 in the schematic)"},
                {48, BoardPinUse::Device, "I2S DIN (codec ASDOUT)", ""},
                {49, BoardPinUse::Free, "", "Not verified (net label GPIO49 in the schematic)"},
                {50, BoardPinUse::Free, "", "Not verified (net label GPIO50 in the schematic)"},
                {51, BoardPinUse::Free, "", "Not verified (net label GPIO51 in the schematic)"},
                {52, BoardPinUse::Free, "", "Not verified (net label GPIO52 in the schematic)"},
                {53, BoardPinUse::Free, "Battery sense", "Divider 68k/100k on VBAT (VBAT x 0.595): ADC2 channel 4"},
                {54, BoardPinUse::Device, "ESP32-C6 reset", "Active high"},
        };

        inline constexpr Board BoardDefinition = {
                .name = "GUITION JC4880P443C",
                .xtalHz = 40'000'000,
                .flashBytes = 16u * 1024u * 1024u,
                .psramBytes = 32u * 1024u * 1024u, // In-package, HEX mode
                .memSpaces =
                        {
                                // Indexed by MemSpace: the same chip as the Olimex board, the same mapping
                                // (see that board's definition for why internal asks for DMA-capable RAM).
                                {.heapCaps = MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT},
                                {.heapCaps = MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT},
                                {.heapCaps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT},
                                {.heapCaps = MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA | MALLOC_CAP_CACHE_ALIGNED},
                                {.heapCaps = MALLOC_CAP_SPM},
                        },
                .i2c =
                        {
                                // Main: touch (GT911 0x5D, or 0x14) and codec (ES8311 0x18). p4da-v2 runs it
                                // at 400 kHz with both. No second bus is brought out.
                                {.port = 0, .sda = 7, .scl = 8, .clockHz = 400'000},
                                {},
                        },
                .usbSerialJtag = true, // USB-C labelled "Full Speed" (GPIO24/25): flashing and the console
                // The Olimex board hands this port to a USB device mode; not enabled here until it is tried.
                .usbDeviceOnConsole = false,
                .uart = {.port = 0, .tx = 37, .rx = 38},
                // GPIO26 is shared with an RS-485 transmitter and its polarity isn't verified: no status LED.
                .statusLed = {},
                // BOOT button: a strapping pin, free as an input once the chip is running.
                .userButton = {.gpio = 35, .activeLow = true},
                .sdCard =
                        {
                                .slot = 0, // Dedicated IOMUX pins; the C6's SDIO is slot 1 (never swap them)
                                .busWidth = 4,
                                .clk = 43,
                                .cmd = 44,
                                .d0 = 39,
                                .d1 = 40,
                                .d2 = 41,
                                .d3 = 42,
                                .cardDetect = {}, // none on this board: a card is assumed present
                                .powerOn = {},    // none: the card's supply is the on-chip LDO 4
                                .ioLdo = 4,
                                .ioLdoMv = 3300,
                        },
                .display =
                        {
                                .bridge = BoardDisplayBridge::St7701s, // no driver yet: the display stage fails and boot goes on
                                .i2c = BoardI2c::Main,
                                .i2cAddr = 0,
                                .dsiLanes = 2,
                                .laneMbps = 500,
                                .phyLdo = 3,
                                .phyLdoMv = 2500,
                                .reset = {.gpio = 5, .activeLow = true},
                                .hasDdc = false,
                                .backlight = {.gpio = 23, .activeLow = false},
                                .hRes = 480, // the panel is portrait; the desktop will turn it
                                .vRes = 800,
                                .pixelClockKhz = 34'000,
                        },
                .usbHost =
                        {
                                // The P4's high-speed OTG controller straight on the "High Speed USB" connector.
                                // VBUS comes from the external 5 V input only: nothing powers it on battery.
                                .portCount = 1,
                                .hasHub = false,
                                .hubReset = {},
                                .vbusOn = {},
                        },
                .ethernet = {}, // none
                .audio =
                        {
                                .codec = BoardAudioCodec::Es8311,
                                .i2c = BoardI2c::Main,
                                .i2cAddr = 0x18,
                                .mclk = 13,
                                .bclk = 12,
                                .ws = 10,
                                .dout = 9,
                                .din = 48,
                                .powerOn = {}, // the codec's supply is not switched
                                .paEnable = {.gpio = 11, .activeLow = false},
                        },
                .touch =
                        {
                                .controller = BoardTouchController::Gt911,
                                .i2c = BoardI2c::Main,
                                .i2cAddr = 0x5D,
                                .i2cAddrAlt = 0x14,
                                .reset = {.gpio = 3, .activeLow = true},
                                .irq = {.gpio = 21, .activeLow = true},
                        },
                .coprocessor =
                        {
                                .present = true,
                                .slot = 1,
                                .clk = 18,
                                .cmd = 19,
                                .d0 = 14,
                                .d1 = 15,
                                .d2 = 16,
                                .d3 = 17,
                                .reset = {.gpio = 54, .activeLow = false},
                        },
                // No serial number of its own: the chip's factory MAC address.
                .serial = chipMacSerial,
                .pins = BoardPins,
                .connectors = {}, // no expansion connector is described yet
                .jpegCodecs = 1,
        };

} // namespace Detail

BMDS_NAMESPACE_END
