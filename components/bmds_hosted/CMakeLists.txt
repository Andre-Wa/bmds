# BMDS's link to the board's ESP32-C6 (Wi-Fi and BLE), over SDIO, by ESP-Hosted (devplan/net.md §9).
#
# The host side of ESP-Hosted is thirdparty/esp_hosted (tools/vendor-esp-hosted.sh fetches and patches
# it): not the ESP-IDF managed component, which needs the IDF's own network stack (esp_netif, lwIP) and
# BMDS has its own lwIP. Without it this component is a stub that says so at boot.

get_filename_component(hosted "${CMAKE_CURRENT_LIST_DIR}/../../thirdparty/esp_hosted" ABSOLUTE)

if(NOT EXISTS "${hosted}/host/drivers/rpc/wrap/rpc_wrap.c")
    message(WARNING "bmds_hosted: thirdparty/esp_hosted is missing (run tools/vendor-esp-hosted.sh): "
                    "building without the ESP32-C6 link")
    idf_component_register(SRCS src/hosted.cpp
                           INCLUDE_DIRS include
                           PRIV_REQUIRES bmds_core bmds_kernel bmds_board)
    return()
endif()

set(host "${hosted}/host")
set(common "${hosted}/common")

# What ESP-Hosted's own CMake builds for the SDIO transport, less the Wi-Fi API of the IDF's esp_wifi
# (esp_wifi_weak.c, esp_hosted_api.c), the OTA, the command line and the start-up hook that starts the
# link before app_main (port_esp_hosted_host_init.c): BMDS starts it, from a boot stage.
set(vendored
    ${host}/api/src/esp_hosted_transport_config.c
    ${host}/drivers/transport/transport_drv.c
    ${host}/drivers/transport/transport_util.c
    ${host}/drivers/transport/sdio/sdio_drv.c
    ${host}/drivers/serial/serial_ll_if.c
    ${host}/drivers/serial/serial_drv.c
    ${host}/drivers/virtual_serial_if/serial_if.c
    ${host}/drivers/rpc/core/rpc_core.c
    ${host}/drivers/rpc/core/rpc_req.c
    ${host}/drivers/rpc/core/rpc_rsp.c
    ${host}/drivers/rpc/core/rpc_evt.c
    ${host}/drivers/rpc/core/rpc_utils.c
    ${host}/drivers/rpc/slaveif/rpc_slave_if.c
    ${host}/drivers/rpc/wrap/rpc_wrap.c
    ${host}/drivers/bt/hci_stub_drv.c
    ${host}/drivers/power_save/power_save_drv.c
    ${host}/utils/stats.c
    ${host}/port/esp/freertos/src/port_esp_hosted_host_os.c
    ${host}/port/esp/freertos/src/port_esp_hosted_host_transport_defaults.c
    ${host}/port/esp/freertos/src/port_esp_hosted_host_sdio.c
    ${common}/protobuf-c/protobuf-c/protobuf-c.c
    ${common}/proto/esp_hosted_rpc.pb-c.c
    ${common}/mempool/mempool_ll.c
    ${common}/mempool/mempool.c)

set(private_includes
    ${host}
    ${host}/api/include
    ${host}/api/priv
    ${host}/drivers/transport
    ${host}/drivers/transport/sdio
    ${host}/drivers/serial
    ${host}/drivers/virtual_serial_if
    ${host}/drivers/rpc/core
    ${host}/drivers/rpc/slaveif
    ${host}/drivers/rpc/wrap
    ${host}/drivers/bt
    ${host}/drivers/power_save
    ${host}/utils
    ${host}/port/esp/freertos/include
    ${common}
    ${common}/log
    ${common}/rpc
    ${common}/transport
    ${common}/protobuf-c
    ${common}/proto
    ${common}/mempool/include
    ${common}/utils)

# The IDF's esp_wifi, esp_netif and wpa_supplicant are here for their headers (the Wi-Fi types ESP-Hosted
# speaks in); nothing of them is called, so none of their objects, nor the IDF's lwIP, is linked.
idf_component_register(SRCS src/hosted.cpp src/hosted_glue.c ${vendored}
                       INCLUDE_DIRS include
                       PRIV_INCLUDE_DIRS ${private_includes}
                       PRIV_REQUIRES bmds_core bmds_kernel bmds_board
                                     esp_wifi esp_netif esp_event esp_timer esp_system esp_sleep esp_hw_support esp_mm
                                     esp_driver_gpio esp_driver_sdmmc esp_driver_dma esp_hal_sd esp_hal_uart sdmmc
                                     hal soc heap wpa_supplicant)

# The Kconfig symbols ESP-Hosted reads, fixed for this board (an ESP32-C6 on SDIO slot 1).
set(config "${CMAKE_CURRENT_LIST_DIR}/include/bmds_hosted_config.h")
set_source_files_properties(${vendored} PROPERTIES COMPILE_OPTIONS "-w;-include;${config}")
set_source_files_properties(src/hosted_glue.c PROPERTIES COMPILE_OPTIONS "-include;${config}")
target_compile_definitions(${COMPONENT_LIB} PRIVATE BMDS_HOSTED_PRESENT=1)
