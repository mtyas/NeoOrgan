#!/usr/bin/env bash
# Cross-compile the NeoOrgan LV2 plugin for aarch64 Linux.
#
# On Debian/Ubuntu:
#   sudo dpkg --add-architecture arm64
#   sudo apt-get install --no-install-recommends \
#     cmake ninja-build pkg-config crossbuild-essential-arm64 qemu-user-static \
#     libasound2-dev:arm64 libfreetype6-dev:arm64 libfontconfig1-dev:arm64 \
#     libx11-dev:arm64 libxext-dev:arm64 libxinerama-dev:arm64 \
#     libxcursor-dev:arm64 libxrandr-dev:arm64
#
# Usage:
#   ./scripts/build-arm64.sh [build-directory]

set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
project_dir="$(dirname -- "$script_dir")"
build_dir="${1:-$project_dir/build-arm64}"

cmake -S "$project_dir" -B "$build_dir" -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$project_dir/cmake/aarch64-linux-gnu.cmake" \
    -DCMAKE_BUILD_TYPE=Release

cmake --build "$build_dir" --target NeoOrgan_LV2 --parallel "$(nproc)"

echo "LV2 bundle: $build_dir/NeoOrgan_artefacts/Release/LV2/NeoOrgan.lv2"
