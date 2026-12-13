#!/usr/bin/env bash
# Build Mesa (Turnip + Freedreno) for Android aarch64.
# Requires the Android NDK and meson.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
BUILD=${1:-$HERE/build-android}

meson setup "$BUILD" "${MESA_SRC:-$HERE/../../mesa}" \
	--cross-file "$HERE/cross-aarch64-android.ini" \
	-Dplatforms=android \
	-Dplatform-sdk-version=36 \
	-Dgallium-drivers=freedreno \
	-Dvulkan-drivers=freedreno \
	-Dbuildtype=release
ninja -C "$BUILD"
