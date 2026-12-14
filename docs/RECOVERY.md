# Recovery: getting the phone back

`fastboot boot` never writes a partition, so the phone always boots the
stock Android system after a reset. There is no flashing involved in the
normal test loop.

## 1. Black screen / hung kernel

Long-press **Power for 10-15 seconds** (PMIC hard reset). The phone reboots
into the stock boot image (Android + KernelSU). Nothing was written.

If it lands in fastboot instead, run:

```sh
fastboot reboot
```

## 2. adb after any reboot

Wired adb is broken on this phone; adb is used over Wi-Fi and
`persist.adb.tcp.port=47293` is set, so adbd comes back on port 5555:

```sh
./scripts/adb-net.sh                 # scans the LAN and connects
adb connect 192.168.10.100:47293      # or the known address
```

fastboot always uses the USB cable.

## 3. Test loop that is safe to leave unattended

- Boot with `fastboot boot out/boot-*.img` (no writes).
- The image carries lockup detectors: `panic=10 panic_on_oops=1
  hardlockup_panic=1 softlockup_panic=1 hung_task_panic=1
  hung_task_timeout_secs=15 nmi_watchdog=1 panic_on_rcu_stall=1`
  so a lockup panics and reboots by itself.
- Logs survive in ramoops; read them from Android:

```sh
./scripts/next-test.sh out/boot-safe.img 192.168.10.100:47293
```

## 4. If a test ever gets flashed

Only `boot_a` / `vendor_boot_a` / `init_boot_a` are ever written, and only
with the stock images in `fw_vantage/` kept as rollback:

```sh
fastboot flash boot_a        fw_vantage/boot.img
fastboot flash vendor_boot_a fw_vantage/vendor_boot.img
fastboot flash init_boot_a   fw_vantage/init_boot_ksu.img
fastboot reboot
```

`userdata` and `metadata` are never touched.
