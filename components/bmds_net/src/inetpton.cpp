/**
 * @file      inetpton.cpp
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * lwip_inet_pton() and lwip_inet_ntop(), for ESP-IDF's mbedTLS.
 *
 * mbedTLS's x509_crt.c (an IP address in a certificate) calls inet_pton(), which the IDF's headers
 * turn into lwip_inet_pton() whenever the IDF's own lwIP is in the build: a component of this
 * firmware that requires esp_netif or esp_wifi (bmds_hosted, for the types of its Wi-Fi API) puts it
 * there. BMDS has its own lwIP, without sockets, and doesn't link the IDF's. Without these
 * definitions, the linker takes lwip_inet_pton() from the IDF's liblwip.a, whose sockets.c pulls in
 * most of the rest of it (tcp, netif, ip4, dns...), and those define what this firmware's lwIP
 * already does.
 *
 * These are here, in a whole-archive component, so that they are in the link before the IDF's lwIP
 * is searched. IPv4 only (LWIP_IPV6 is 0).
 */

#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace {

        constexpr int AfInet = 2; // lwIP's AF_INET (its sockets header isn't built here)

        // Parses "a.b.c.d" as inet_pton() does: four decimal numbers of up to three digits, each at most
        // 255 and without a leading zero (no "1.2", no hexadecimal, no octal). True if all of @p text was it.
        bool parseIpv4(const char *text, uint8_t out[4]) {
                for (int field = 0; field < 4; ++field) {
                        if (*text < '0' || *text > '9') return false;
                        const bool leadingZero = *text == '0';
                        unsigned   value = 0;
                        int        digits = 0;
                        while (*text >= '0' && *text <= '9') {
                                value = value * 10 + static_cast<unsigned>(*text - '0');
                                if (++digits > 3 || value > 255) return false;
                                ++text;
                        }
                        if (leadingZero && digits > 1) return false;
                        out[field] = static_cast<uint8_t>(value);
                        if (field < 3) {
                                if (*text != '.') return false;
                                ++text;
                        }
                }
                return *text == '\0';
        }

} // namespace

extern "C" {

int lwip_inet_pton(int af, const char *src, void *dst) {
        if (af != AfInet) {
                errno = EAFNOSUPPORT;
                return -1;
        }
        uint8_t address[4];
        if (src == nullptr || dst == nullptr || !parseIpv4(src, address)) return 0;
        for (int i = 0; i < 4; ++i) static_cast<uint8_t *>(dst)[i] = address[i];
        return 1;
}

const char *lwip_inet_ntop(int af, const void *src, char *dst, uint32_t size) {
        if (af != AfInet) {
                errno = EAFNOSUPPORT;
                return nullptr;
        }
        const auto *a = static_cast<const uint8_t *>(src);
        char        text[16];
        const int   length = std::snprintf(text, sizeof(text), "%u.%u.%u.%u", unsigned(a[0]), unsigned(a[1]),
                                           unsigned(a[2]), unsigned(a[3]));
        if (length < 0 || static_cast<uint32_t>(length) + 1 > size) {
                errno = ENOSPC;
                return nullptr;
        }
        for (int i = 0; i <= length; ++i) dst[i] = text[i];
        return dst;
}

} // extern "C"
