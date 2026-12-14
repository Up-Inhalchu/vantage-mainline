#!/usr/bin/env bash
# Summarise a pstore / last-kmsg dump from a mainline bring-up boot.
#
# Usage: ./scripts/pstore_report.sh <dump-file>
set -euo pipefail

F=${1:?usage: $0 <dump-file>}

echo "== which kernel produced it =="
grep -a -m1 -o 'Linux version [^ ]*' "$F" || echo "  (no version line)"
echo

echo "== errors and probes of interest =="
grep -a -nE 'qnoc|interconnect|rpmh|spmi|ufs|adreno|gpu|dpu|dsi|panel|dwc3|usb|regulator|initcall|probe with driver' "$F" |
	tail -40 || true
echo

echo "== last 30 lines =="
tail -30 "$F"
