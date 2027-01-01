/**
 * @file      hosted.cpp
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * The board's ESP32-C6 coprocessor, over SDIO, by ESP-Hosted (devplan/net.md §9).
 */

#include <bmds/board.h>
#include <bmds/hosted.h>
#include <bmds/log.h>
#include <bmds/task.h>

#ifdef BMDS_HOSTED_PRESENT
#include "hosted_glue.h"
#endif

BMDS_NAMESPACE_BEGIN

#ifdef BMDS_HOSTED_PRESENT

namespace {

        constexpr unsigned LinkWaitMs = 5'000; // after the connection: for the up notice (the connection waits itself)
        constexpr unsigned TaskPriority = 3;
        constexpr size_t   TaskStack = 4096;

        constinit Task task;

        void entry(void *) {
                const int err = bmds_hosted_start();
                const int connected = err != 0 ? err : bmds_hosted_connect(); // blocks: the reset and the card's init
                if (err != 0) {
                        bmdsErr("Hosted: the link didn't start (esp_err 0x%x)", unsigned(err));
                } else {
                        unsigned waited = 0;
                        while (connected == 0 && !bmds_hosted_is_up() && waited < LinkWaitMs) {
                                Task::sleep(100);
                                waited += 100;
                        }
                        if (connected != 0 || !bmds_hosted_is_up()) {
                                bmdsErr("Hosted: the ESP32-C6 didn't answer (esp_err 0x%x): is its firmware 2.12.9, "
                                        "and is the SDIO wiring the one in the board definition?",
                                        unsigned(connected));
                        } else {
                                unsigned major = 0, minor = 0, patch = 0, hostMajor = 0, hostMinor = 0, hostPatch = 0;
                                bmds_hosted_host_version(&hostMajor, &hostMinor, &hostPatch);
                                if (bmds_hosted_fw_version(&major, &minor, &patch) != 0) {
                                        bmdsErr("Hosted: the link is up, but the ESP32-C6's firmware version wasn't read");
                                } else if (major == hostMajor && minor == hostMinor) {
                                        bmdsInfo("Hosted: ESP32-C6 firmware %u.%u.%u, host %u.%u.%u", major, minor, patch,
                                                 hostMajor, hostMinor, hostPatch);
                                } else {
                                        bmdsWarn("Hosted: ESP32-C6 firmware %u.%u.%u, but the host is %u.%u.%u: they "
                                                 "have to match",
                                                 major, minor, patch, hostMajor, hostMinor, hostPatch);
                                }
                        }
                }
                for (;;) Task::sleep(60'000);
        }

} // namespace

Error Hosted::init() {
        if (!board().coprocessor.present) return Error::Ok;
        Task::Config tc;
        tc.name = "hosted";
        tc.priority = TaskPriority;
        tc.stackBytes = TaskStack;
        return task.start(tc, entry, nullptr);
}

#else // BMDS_HOSTED_PRESENT

Error Hosted::init() {
        if (board().coprocessor.present)
                bmdsWarn("Hosted: not built in: run tools/vendor-esp-hosted.sh and build again");
        return Error::Ok;
}

#endif // BMDS_HOSTED_PRESENT

BMDS_NAMESPACE_END
