#!/usr/bin/env bash
# Move the port to a newer Linux -rc (or final) base.
#
# Usage: ./scripts/upgrade-base.sh v7.4-rc7 [revision]
#
# Clones the tag from git.kernel.org, applies the CachyOS PRJC patch, the
# PRJC manual fixes and this repository's overlay (without the rc6 snapshot
# of the two PRJC-touched scheduler files), builds and verifies.
set -euo pipefail

TAG=${1:?usage: $0 <git tag, e.g. v7.4-rc7> [rN]}
REV=${2:-r1}
HERE=$(cd "$(dirname "$0")/.." && pwd)
NAME=linux-${TAG#v}
DEST=${DEST:-$(dirname "$HERE")/$NAME}

if [ ! -d "$DEST/.git" ]; then
	echo "== cloning $TAG into $DEST =="
	git clone --depth 1 --branch "$TAG" \
		https://git.kernel.org/pub/scm/linux/kernel/git/torvalds/linux.git "$DEST"
fi

echo "== building $TAG =="
SKIP_SCHED_OVERLAY=1 "$HERE/scripts/build.sh" "$DEST" "$REV"

echo
echo "== verifying =="
"$HERE/scripts/verify.sh" "$DEST"

echo
echo "release: $(make -s -C "$DEST" ARCH=arm64 LLVM=1 kernelrelease | tail -1)"
echo "image:   $DEST/arch/arm64/boot/Image"
