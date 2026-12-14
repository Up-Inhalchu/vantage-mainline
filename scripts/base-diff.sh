#!/usr/bin/env bash
# Report which files replaced by overlay/ changed between two kernel bases.
#
# Usage: ./scripts/base-diff.sh <old-tree> <new-tree>
#
# Whole-file overlays carry the older base's content, so any file that the
# new base changed upstream would lose those changes. Run this before
# moving the port to a newer -rc and re-check the listed files.
set -euo pipefail

OLD=${1:?usage: $0 <old-tree> <new-tree>}
NEW=${2:?usage: $0 <old-tree> <new-tree>}
HERE=$(cd "$(dirname "$0")/.." && pwd)

changed=0
missing=0
while IFS= read -r f; do
	if [ ! -f "$OLD/$f" ]; then
		missing=$((missing + 1))
		continue
	fi
	if [ ! -f "$NEW/$f" ]; then
		echo "removed upstream: $f"
		changed=$((changed + 1))
		continue
	fi
	if ! cmp -s "$OLD/$f" "$NEW/$f"; then
		echo "changed upstream: $f"
		changed=$((changed + 1))
	fi
done < <(cd "$HERE/overlay" && find . -type f | sed 's|^\./||')

echo
echo "$changed overlay file(s) differ between the bases, $missing are new files"
[ "$changed" -eq 0 ] && echo "overlay is safe to reuse as-is"
