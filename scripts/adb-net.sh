#!/usr/bin/env bash
# Connect to the phone's adb over the network after a reboot.
#
# Usage: ./scripts/adb-net.sh [ip[:port]] [port]
#   default: try the preferred fixed address, then scan the local /24
#   for an adbd listening on 5555
#
# Wired adb does not work on this phone; adb is reached over Wi-Fi and
# `persist.adb.tcp.port=5555` is set on the device so it comes back after
# every boot. fastboot still uses USB.
set -uo pipefail

ADB=${ADB:-adb}
HOST=${1:-}
PORT=${2:-5555}
FIXED_IP=${VANTAGE_ADB_IP:-192.168.10.234}

try() {
	timeout 8 $ADB connect "$1:$2" >/dev/null 2>&1
	$ADB devices | awk -v want="$1:$2" 'NR>1 && $1==want && $2=="device"{print $1; found=1; exit} END{exit !found}'
}

if [ -n "$HOST" ]; then
	h=${HOST%:*}
	p=${HOST#*:}; [ "$p" = "$HOST" ] && p=$PORT
	if s=$(try "$h" "$p"); then echo "$s"; exit 0; fi
	echo "no device at $h:$p" >&2
	exit 1
fi

if s=$(try "$FIXED_IP" "$PORT"); then echo "$s"; exit 0; fi

base=$(ip -4 route get 1.1.1.1 2>/dev/null | awk '{for(i=1;i<=NF;i++) if ($i=="src") {print $(i+1); exit}}')
[ -n "${base:-}" ] || { echo "cannot determine local address" >&2; exit 1; }
prefix=${base%.*}

found=""
for i in $(seq 1 254); do
	( timeout 0.4 bash -c "</dev/tcp/$prefix.$i/$PORT" 2>/dev/null && echo "$prefix.$i" ) &
done | while read -r ip; do
	if s=$(try "$ip" "$PORT"); then
		echo "$s"
		exit 0
	fi
done
exit 1
