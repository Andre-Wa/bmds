#!/bin/sh
# Fetches the host side of ESP-Hosted (Espressif's ESP32-P4 <-> ESP32-C6 SDIO link, Apache-2.0) at
# version 2.12.9 into thirdparty/esp_hosted, and applies BMDS's changes (thirdparty/esp_hosted.patch).
#
# 2.12.9 is the version the board's ESP32-C6 runs (the slave): the host and the slave have to match.
# BMDS keeps this in thirdparty/ rather than as an ESP-IDF managed component because that component
# needs the IDF's own network stack (esp_netif, lwIP), and BMDS has its own lwIP.
#
# Usage: tools/vendor-esp-hosted.sh [PATH]   PATH: a checkout of esp-hosted-mcu to use instead of cloning.
set -eu

URL=https://github.com/espressif/esp-hosted-mcu.git
REV=048c92ba1328a8d9b1acc53ac03eaf426d8d0f7f   # "Bumped version to 2.12.9"

root=$(cd "$(dirname "$0")/.." && pwd)
dest="$root/thirdparty/esp_hosted"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

if [ $# -ge 1 ]; then
        src=$1
else
        echo "Cloning $URL (a blobless clone: some minutes the first time)"
        git clone -q --filter=blob:none --no-checkout "$URL" "$tmp/src"
        src="$tmp/src"
fi
git -C "$src" checkout -q "$REV"
# protobuf-c is a submodule (v1.4.1): the RPC's messages are made with it
git -C "$src" submodule update --init common/protobuf-c

rm -rf "$dest"
mkdir -p "$dest"
for p in host common LICENSE; do
        cp -r "$src/$p" "$dest/"
done
# protobuf-c: its library only (not its tests, docs and build files), and no link to its git directory
rm -f "$dest/common/protobuf-c/.git"
find "$dest/common/protobuf-c" -mindepth 1 -maxdepth 1 ! -name protobuf-c ! -name LICENSE -exec rm -rf {} +
patch -p1 -d "$dest" < "$root/thirdparty/esp_hosted.patch"
echo "ESP-Hosted $(sed -n 's/^version: "\(.*\)"/\1/p' "$src/idf_component.yml") is in $dest"
