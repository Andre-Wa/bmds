/**
 * @file      hosted_glue.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * What BMDS needs of ESP-Hosted's host side, in plain C (its headers aren't C++'s): the code that
 * calls it is hosted_glue.c, in C; hosted.cpp calls this.
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/** Sets the link up: the transport's tasks and the RPC. Doesn't talk to the coprocessor yet. 0, or an `esp_err_t`. Once. */
int bmds_hosted_start(void);

/**
 * Connects to the coprocessor: resets it (its reset line) and brings up the SDIO card, then waits for it to be
 * ready. This is what esp_hosted_connect_to_slave() does, and what esp_hosted_init() leaves out. It blocks, for
 * about 2 seconds if the coprocessor answers and up to some 20 if it doesn't. 0, or an `esp_err_t`.
 */
int bmds_hosted_connect(void);

/** Nonzero once the coprocessor has answered on the transport. */
int bmds_hosted_is_up(void);

/** The coprocessor's firmware version. 0, or an `esp_err_t`. The link has to be up. */
int bmds_hosted_fw_version(unsigned *major, unsigned *minor, unsigned *patch);

/** The version of this host side. */
void bmds_hosted_host_version(unsigned *major, unsigned *minor, unsigned *patch);

/** Whether the network interface of a Wi-Fi interface (STA 0, AP 1) is up: BMDS's, once it has one. */
int bmds_hosted_netif_started(int wifi_if);

#ifdef __cplusplus
}
#endif
