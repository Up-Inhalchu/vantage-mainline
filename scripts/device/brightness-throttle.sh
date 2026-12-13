#!/system/bin/sh
# Overheat / low-battery brightness throttling helper for vantage.
#
# Run on the phone (Termux or adb shell) with root:
#   su -c 'sh /data/local/tmp/brightness-throttle.sh report'
#   su -c 'sh /data/local/tmp/brightness-throttle.sh disable'
#   su -c 'sh /data/local/tmp/brightness-throttle.sh restore'
#
# Nothing is written to a partition: all changes are runtime settings or
# sysfs values and are reverted by "restore" (or a reboot).

ACTION=${1:-report}
STATE=/data/local/tmp/brightness-throttle.state

report() {
	echo "== props =="
	getprop | grep -iE 'thermal|brightness|backlight|display\.' | head -30
	echo
	echo "== battery saver =="
	settings get global low_power
	settings get global low_power_sticky
	settings get global low_power_trigger_level
	settings get global battery_saver_constants
	echo
	echo "== display throttling =="
	dumpsys display 2>/dev/null | grep -iE 'mThermalBrightness|mPowerThrottl|BrightnessThrottle' | head -10
	echo
	echo "== thermal cooling devices =="
	for c in /sys/class/thermal/cooling_device*; do
		[ -e "$c/type" ] || continue
		printf '%s %-24s cur=%s max=%s\n' "${c##*/}" "$(cat $c/type)" \
			"$(cat $c/cur_state 2>/dev/null)" "$(cat $c/max_state 2>/dev/null)"
	done
	echo
	echo "== thermal zones using the panel =="
	for z in /sys/class/thermal/thermal_zone*; do
		[ -e "$z/type" ] || continue
		for m in "$z"/cdev*_trip_point; do
			[ -e "$m" ] || continue
			trip=$(cat "$m")
			cd_type=$(cat /sys/class/thermal/cooling_device$trip/type 2>/dev/null)
			case "$cd_type" in
			*panel*|*backlight*|*display*)
				echo "${z##*/} $(cat $z/type) -> $cd_type (trip $m)"
				;;
			esac
		done
	done
	echo
	echo "== overlays =="
	cmd overlay list --user 0 2>/dev/null | head -40
}

disable() {
	echo "== disabling battery saver brightness dimming =="
	settings put global low_power 0
	echo "battery saver off (was: $(cat $STATE 2>/dev/null || echo unknown))"

	# Force the panel backlight cooling device to 0. The thermal governor can
	# set it again on the next trip, this only proves the mechanism.
	for c in /sys/class/thermal/cooling_device*; do
		t=$(cat "$c/type" 2>/dev/null)
		case "$t" in
		*panel*|*backlight*)
			echo "$c $t" >> "$STATE"
			echo "forcing ${c##*/} ($t) cur_state=0"
			echo 0 > "$c/cur_state" 2>/dev/null
			;;
		esac
	done
	echo
	echo "If brightness still drops, the vendor display stack is doing it;"
	echo "run 'report' and send the output."
}

restore() {
	echo "== restoring =="
	settings put global low_power 1
	if [ -f "$STATE" ]; then
		while read -r c t; do
			echo "reset ${c##*/} ($t)"
			echo 0 > "$c/cur_state" 2>/dev/null
		done < "$STATE"
		rm -f "$STATE"
	fi
	echo "done (reboot also restores everything)"
}

case "$ACTION" in
report) report ;;
disable) disable ;;
restore) restore ;;
*) echo "usage: $0 [report|disable|restore]"; exit 1 ;;
esac
