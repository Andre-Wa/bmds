/**
 * @file      hosted.h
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
 * @brief The board's ESP32-C6 coprocessor (Wi-Fi and BLE) as seen from the ESP32-P4, over SDIO, by ESP-Hosted
 *        (devplan/net.md §9).
 *
 * The first step: bring the link up and read the coprocessor's firmware version. Its Wi-Fi and BLE come
 * on top of this.
 *
 * ESP-Hosted's host side is thirdparty/esp_hosted (tools/vendor-esp-hosted.sh); its firmware, on the
 * coprocessor, has to be the same version (2.12.9).
 *
 * @par Thread Safety
 * `init()` once, at boot.
 */
class Hosted {
        public:
                /**
                 * @brief Boot stage: starts the link to the coprocessor, if the board has one, in a task: the
                 *        boot does not wait for it, and a link that doesn't come up is logged, not an error.
                 * @return `Ok` (also if there is no coprocessor), or the task's error.
                 */
                static Error init();
};

BMDS_NAMESPACE_END
