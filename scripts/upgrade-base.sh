#!/usr/bin/env bash
# Move the port to a newer Linux -rc (or final) base.
#
# Usage: ./scripts/upgrade-base.sh v7.4-rc7 [revision]
#
# Clones the tag from git.kernel.org, applies the CachyOS PRJC patch, the
# PRJC manual fixes and this repository's overlay (without the rc6 snapshot
# of the two PRJC-touched scheduler files), builds and verifies.
set -euo pipefail

SRC=${1:?usage: $0 <git tag | local .zip/.tar.gz> [rN]}
REV=${2:-r1}
HERE=$(cd "$(dirname "$0")/.." && pwd)
PARENT=$(dirname "$HERE")

if [ -f "$SRC" ]; then
	# Local archive, e.g. the GitHub "archive/refs/tags/v7.4-rc7.zip".
	echo "== extracting $(basename "$SRC") =="
	case "$SRC" in
	*.zip) unzip -q -o "$SRC" -d "$PARENT" ;;
	*.tar.gz|*.tgz) tar -xzf "$SRC" -C "$PARENT" ;;
	*.tar.xz) tar -xJf "$SRC" -C "$PARENT" ;;
	*) echo "unsupported archive: $SRC" >&2; exit 1 ;;
	esac
	# The archive holds one top-level directory.
	DEST=$(find "$PARENT" -maxdepth 1 -type d -name 'linux-7.4*' -newer "$SRC" | head -1)
	[ -n "$DEST" ] || DEST=$(find "$PARENT" -maxdepth 1 -type d -name 'linux-7.4*' | sort | tail -1)
	TAG=local
else
	TAG=$SRC
	NAME=linux-${TAG#v}
	DEST=${DEST:-$PARENT/$NAME}
	if [ ! -f "$DEST/Makefile" ]; then
		echo "== cloning $TAG into $DEST =="
		git clone --depth 1 --branch "$TAG" \
			https://github.com/torvalds/linux "$DEST"
	fi
fi

echo "== building $TAG =="
SKIP_SCHED_OVERLAY=1 "$HERE/scripts/build.sh" "$DEST" "$REV"

echo
echo "== verifying =="
"$HERE/scripts/verify.sh" "$DEST"

echo
echo "release: $(make -s -C "$DEST" ARCH=arm64 LLVM=1 kernelrelease | tail -1)"
echo "image:   $DEST/arch/arm64/boot/Image"
