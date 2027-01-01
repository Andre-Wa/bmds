/**
 * @file      bmds_hosted_config.h
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * The Kconfig symbols the host side of ESP-Hosted (thirdparty/esp_hosted) reads, for this board: the
 * ESP32-P4's SDMMC slot 1 on the SDIO pins of its ESP32-C6 coprocessor, 4 bits wide at 40 MHz, the
 * coprocessor's reset on GPIO54 (active high). The values are the defaults of ESP-Hosted's Kconfig
 * and what p4da-v2 runs, so that the host behaves as it does there. It is forced into every source
 * of the host side (`-include`), as BMDS doesn't take that Kconfig into its menus.
 *
 * Wi-Fi's options are left out (BMDS has its own network stack: the link carries frames), and so
 * are the others' (SPI, UART, Bluetooth, OpenThread, power saving), which an unset symbol turns off.
 */

#pragma once

#define CONFIG_ESP_HOSTED_ENABLED 1
#define CONFIG_ESP_HOSTED_SDIO_HOST_INTERFACE 1
#define CONFIG_ESP_HOSTED_CP_TARGET_ESP32C6 1

// The SDIO bus: the pins match the ESP32-P4 Function EV Board's, and so do the GUITION's.
#define CONFIG_ESP_HOSTED_SDIO_SLOT 1
#define CONFIG_ESP_HOSTED_SDIO_BUS_WIDTH 4
#define CONFIG_ESP_HOSTED_SDIO_CLOCK_FREQ_KHZ 40000
#define CONFIG_ESP_HOSTED_SDIO_PIN_CLK 18
#define CONFIG_ESP_HOSTED_SDIO_PIN_CMD 19
#define CONFIG_ESP_HOSTED_SDIO_PIN_D0 14
#define CONFIG_ESP_HOSTED_SDIO_PIN_D1 15
#define CONFIG_ESP_HOSTED_SDIO_PIN_D2 16
#define CONFIG_ESP_HOSTED_SDIO_PIN_D3 17
#define CONFIG_ESP_HOSTED_SDIO_RX_Q_SIZE 20
#define CONFIG_ESP_HOSTED_SDIO_TX_Q_SIZE 20

// The receive mode has to be the coprocessor firmware's: 2.12.9 as ESP-Hosted builds it sends in "streaming"
// mode, and a host in "packet" mode (this symbol unset) stops at the first message with an assert
// ("SDIO mode mismatch: slave is in streaming").
#define CONFIG_ESP_HOSTED_SDIO_OPTIMIZATION_RX_STREAMING_MODE 1

// The coprocessor's reset (active high), pulsed at every boot: BMDS restarts from the USB's reset
// lines while the coprocessor stays powered, and a known state is worth the wait.
#define CONFIG_ESP_HOSTED_GPIO_SLAVE_RESET_SLAVE 54
#define CONFIG_ESP_HOSTED_SDIO_RESET_DELAY_MS 1500
#define CONFIG_ESP_HOSTED_SLAVE_RESET_ON_EVERY_HOST_BOOTUP 1
#define CONFIG_ESP_HOSTED_TRANSPORT_RESTART_ON_FAILURE 1

#define CONFIG_ESP_HOSTED_DFLT_TASK_STACK 3072
#define CONFIG_ESP_HOSTED_USE_MEMPOOL 1
#define CONFIG_ESP_HOSTED_MAX_SIMULTANEOUS_SYNC_RPC_REQUESTS 5
#define CONFIG_ESP_HOSTED_MAX_SIMULTANEOUS_ASYNC_RPC_REQUESTS 5

// The custom messages of the RPC (Kconfig's default). Left off, its sources disagree with themselves:
// rpc_core.h declares the functions with `#if H_PEER_DATA_TRANSFER` (0 when off) and rpc_slave_if.c
// defines them with `#ifdef` (defined as 0 is still defined).
#define CONFIG_ESP_HOSTED_ENABLE_PEER_DATA_TRANSFER 1
#define CONFIG_ESP_HOSTED_MAX_CUSTOM_MSG_HANDLERS 3
