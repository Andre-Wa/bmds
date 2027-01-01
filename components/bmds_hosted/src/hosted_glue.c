/**
 * @file      hosted_glue.c
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * The start of ESP-Hosted's host side, as esp_hosted_init() does it, without its Wi-Fi channels: the
 * frames of the coprocessor's two Wi-Fi interfaces have nowhere to go yet and are dropped. In C, with
 * bmds_hosted_config.h forced in (see CMakeLists.txt).
 */

#include <stdbool.h>
#include <stdlib.h>
#include "esp_err.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_hosted_host_fw_ver.h"
#include "esp_hosted_transport_config.h"
#include "rpc_wrap.h"
#include "transport_drv.h"
#include "hosted_glue.h"

static const char *TAG = "bmds_hosted";

static volatile int started = 0;
static volatile int up = 0;

// The transport is up: the coprocessor answered.
static void transport_active(void) {
        up = 1;
}

// A frame of a Wi-Fi interface of the coprocessor. The buffer is ours to free (the transport hands it
// over and doesn't free it when this returns 0).
static esp_err_t frame_received(void *handle, void *buffer, void *to_free, size_t length) {
        (void)handle;
        (void)buffer;
        (void)length;
        free(to_free);
        return ESP_OK;
}

int bmds_hosted_start(void) {
        if (started) return ESP_OK;
        // ESP-Hosted posts its events (the transport up) to the default event loop.
        esp_err_t err = esp_event_loop_create_default();
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) return err;
        if (!esp_hosted_is_config_valid()) {
                err = esp_hosted_set_default_config();
                if (err != ESP_OK) return err;
        }
        const esp_hosted_if_type_t interfaces[] = {ESP_STA_IF, ESP_AP_IF};
        for (size_t i = 0; i < sizeof(interfaces) / sizeof(interfaces[0]); ++i) {
                transport_channel_tx_fn_t tx = NULL;
                if (transport_drv_add_channel(NULL, interfaces[i], 0, &tx, frame_received) == NULL) return ESP_FAIL;
        }
        err = setup_transport(transport_active);
        if (err != ESP_OK) return err;
        err = rpc_init();
        if (err != ESP_OK) return err;
        err = rpc_register_event_callbacks();
        if (err != ESP_OK) return err;
        started = 1;
        ESP_LOGI(TAG, "the link to the coprocessor is set up");
        return ESP_OK;
}

int bmds_hosted_connect(void) {
        if (!started) return ESP_ERR_INVALID_STATE;
        ESP_LOGI(TAG, "connecting to the coprocessor (reset on GPIO54, then the SDIO card)");
        return transport_drv_reconfigure();
}

int bmds_hosted_is_up(void) {
        return up;
}

int bmds_hosted_fw_version(unsigned *major, unsigned *minor, unsigned *patch) {
        esp_hosted_coprocessor_fwver_t version = {0};
        const esp_err_t err = rpc_get_coprocessor_fwversion(&version);
        if (err != ESP_OK) return err;
        *major = version.major1;
        *minor = version.minor1;
        *patch = version.patch1;
        return ESP_OK;
}

void bmds_hosted_host_version(unsigned *major, unsigned *minor, unsigned *patch) {
        *major = ESP_HOSTED_VERSION_MAJOR_1;
        *minor = ESP_HOSTED_VERSION_MINOR_1;
        *patch = ESP_HOSTED_VERSION_PATCH_1;
}

// BMDS has no Wi-Fi network interface yet.
int bmds_hosted_netif_started(int wifi_if) {
        (void)wifi_if;
        return 0;
}
