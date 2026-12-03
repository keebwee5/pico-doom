#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 2 ]]; then
    printf 'Usage: %s THUMBY_CHECKOUT NEW_BUILD_DIRECTORY\n' "$0" >&2
    exit 2
fi

platform=$(cd "$(dirname "$0")/../firmware/game/doom" && pwd)
upstream=$(cd "$1" && pwd)
revision=22070a1ef3e24cd3255fcaa29ef95c0f763516fa
if [[ $(git -C "$upstream" rev-parse HEAD) != "$revision" ]]; then
    printf 'Expected ThumbyDOOM revision %s\n' "$revision" >&2
    exit 2
fi
: "${PICO_SDK_PATH:?Set PICO_SDK_PATH to an absolute Pico SDK path}"
mkdir "$2"
output=$(cd "$2" && pwd)
mkdir "$output/source"
git -C "$upstream" archive "$revision" -- device port vendor/rp2040-doom | tar -x -C "$output/source"
patch -d "$output/source" -p1 --batch --fuzz=0 < "$platform/thumby-st7735.patch"

cmake -S "$output/source/device" -B "$output/build" -DPICO_BOARD=pico2_w \
    -DCMAKE_BUILD_TYPE=MinSizeRel -DPICO_SDK_PATH="$PICO_SDK_PATH" \
    -DPICO_DOOM_PLATFORM="$platform" \
    -DPICOTOOL_FETCH_FROM_GIT_PATH="${PICOTOOL_FETCH_FROM_GIT_PATH:-$output/picotool}" \
    -DTFT_MADCTL="${TFT_MADCTL:-0x60}" -DTFT_X_OFFSET="${TFT_X_OFFSET:-0}" \
    -DTFT_Y_OFFSET="${TFT_Y_OFFSET:-0}" -DTFT_SPI_HZ="${TFT_SPI_HZ:-8000000}"
cmake --build "$output/build" --parallel "${BUILD_JOBS:-8}"
elf="$output/build/thumbydoom.elf"
flash_end=$(arm-none-eabi-nm "$elf" | awk '$3 == "__flash_binary_end" {print $1}')
if [[ -z $flash_end || $((16#$flash_end)) -gt $((0x10100000)) ]]; then
    printf 'Firmware overlaps the dedicated WHD flash region or flash end is unknown\n' >&2
    exit 1
fi
test -s "$output/build/thumbydoom.uf2"
arm-none-eabi-size "$elf"
