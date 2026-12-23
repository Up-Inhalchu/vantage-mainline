# Device information to collect

Read-only commands for the stock Android install (SukiSU Nova rooted).
Nothing here writes to a partition.

## One-shot dump (recommended)

```sh
cat > /tmp/vantage-dump.sh <<'EOF'
set +e
echo "===== identity ====="
getprop ro.product.device; getprop ro.board.platform; getprop ro.boot.hardware
getprop ro.boot.soc_model; getprop ro.soc.model; getprop ro.boot.slot_suffix
uname -a
cat /proc/cmdline
echo "===== cpu ====="
grep -E "^(processor|BogoMIPS|Features|CPU implementer|CPU part)" /proc/cpuinfo | head -40
for f in /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq; do echo "$f $(cat $f 2>/dev/null)"; done
echo "===== memory ====="
head -3 /proc/meminfo
echo "===== block / partitions ====="
cat /proc/partitions
ls -l /dev/block/by-name
echo "===== ufs ====="
for d in /sys/class/scsi_device/*/device; do cat $d/model $d/vendor 2>/dev/null; done
echo "===== spmi / pmic ====="
ls /sys/bus/spmi/devices
ls /sys/class/regulator
echo "===== gpu ====="
cat /sys/class/kgsl/kgsl-3d0/gpu_model
cat /sys/class/kgsl/kgsl-3d0/gpu_available_frequencies
cat /sys/class/kgsl/kgsl-3d0/gpu_clock_stats 2>/dev/null | head -5
echo "===== clocks (top) ====="
head -120 /sys/kernel/debug/clk/clk_summary
echo "===== interesting dmesg ====="
dmesg | grep -iE "ufs|adreno|kgsl|gpu|pmic|spmi|rpmh|qcom,cmd-db|interconnect" | head -150
echo "===== brightness / thermal ====="
cmd overlay list --user 0
dumpsys display | grep -iE "brightness|throttl" | head -40
settings list global | grep -iE "brightness|low_power|thermal"
settings list secure | grep -iE "brightness"
getprop | grep -iE "thermal|brightness"
dumpsys thermalservice | head -80
ls /vendor/etc | grep -i thermal
EOF
adb push /tmp/vantage-dump.sh /data/local/tmp/vantage-dump.sh
adb shell su -c 'sh /data/local/tmp/vantage-dump.sh' > vantage-dump.txt 2>&1
```

Send back `vantage-dump.txt`.

## Termux variant (no adb)

Run the same script directly on the phone from Termux:

```sh
cat > ~/vantage-dump.sh <<'EOF'
# ... same commands as above ...
EOF
su -c 'sh /data/data/com.termux/files/home/vantage-dump.sh' \
  > /sdcard/Download/vantage-dump.txt 2>&1
```

Then send `/sdcard/Download/vantage-dump.txt`.

## Bootloader (needs `fastboot` mode)

```sh
fastboot getvar all 2>&1
```

Gives partition sizes, slot state, secure/rollback info.

## What each part is used for

| Data | Used for |
|---|---|
| identity / cmdline | confirm ALOR variant, boot args |
| cpu / cpufreq | CPU OPP tables, cpufreq bring-up |
| meminfo | memory size |
| by-name partitions | boot image sizing, A/B slots |
| UFS model/vendor | UFS quirks |
| spmi devices / regulators | PMIC node names and RPMh rails |
| GPU model/frequencies | A8xx chip id, OPP table |
| clk_summary | compare GCC rates with our driver |
| dmesg | driver probe order, real hardware revisions |
| brightness / thermal | find what lowers brightness (overlay, battery saver, thermal HAL) |
