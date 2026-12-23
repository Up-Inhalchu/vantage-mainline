# Booting the mainline kernel without losing data

The kernel lives in `boot` / `vendor_boot` / `init_boot`. User data lives in
`userdata` / `metadata`. Flashing a kernel image **never** touches user data.

## Prerequisites

- Unlocked bootloader (`flashing_unlocked`)
- `platform-tools` (`adb`, `fastboot`) on the host
- Stock rollback images:
  - `fw_vantage/boot.img`
  - `fw_vantage/vendor_boot.img`
  - `fw_vantage/init_boot_ksu.img` (older rooted init_boot rollback)
  - `fw_vantage/init_boot_working_20261223.img` (current stock Android 17 +
    SukiSU Nova v3.0.0 baseline)

## Build the test images

```sh
./scripts/mkinitramfs.sh
STOCK_VENDOR_BOOT=/path/to/fw_vantage/vendor_boot.img \
  ./scripts/mkimage.sh /path/to/Image /path/to/alor-vantage.dtb
```

Outputs in `out/`: `boot.img`, `vendor_boot.img`, `initramfs.cpio.gz`.

## Option A - zero-flash test (preferred)

```sh
fastboot boot out/boot.img
```

Nothing is written to the device. If it fails, reboot and the stock kernel
is back. Note: `fastboot boot` uses the vendor_boot DTB that is currently
installed, so this only fully tests our DTB after Option B has been done once.

## Option B - flash boot + vendor_boot (still no data loss)

```sh
fastboot flash boot_a        out/boot.img
fastboot flash vendor_boot_a out/vendor_boot.img
fastboot reboot
```

## Rollback

```sh
fastboot flash boot_a        fw_vantage/boot.img
fastboot flash vendor_boot_a fw_vantage/vendor_boot.img
fastboot flash init_boot_a   fw_vantage/init_boot_ksu.img
fastboot reboot
```

## Never do

- `fastboot -w` / factory reset
- `fastboot flash userdata ...` or `fastboot flash metadata ...`
- erasing any partition

Even if the mainline kernel cannot mount `/data`, the data is still on the
partition; flashing the stock boot images back restores the system.

## One command per test round

```sh
./scripts/next-test.sh out/boot-stockdtb-rsc.img 192.168.10.108:38011
```

Boots the image with `fastboot boot` (nothing written), waits for Android,
pulls `/sys/fs/pstore/*` and prints the summary of the mainline log
(`scripts/pstore_report.sh`). The adb serial is the wireless address or the
USB serial.

## Blind debugging (no UART)

`fastboot boot out/boot-panic.img` boots a diagnostic image whose init
panics on purpose (`hr.panic=1 panic=10`). On panic the kernel stores its
dmesg in the ramoops record area and reboots after 10 s. Android then saves
that record as `SYSTEM_LAST_KMSG` in `/data/system/dropbox`, which can be
read over adb:

```sh
adb shell 'su -c "cat /data/system/dropbox/SYSTEM_LAST_KMSG@*.txt.gz"' > last.gz
gunzip -c last.gz | less
```

## Built-in DTB handoff (no vendor_boot flash)

With `CONFIG_ARM64_FDT_HANDOFF=y` the kernel Image embeds the device tree
named by `CONFIG_ARM64_FDT_HANDOFF_DTB` (default
`kaanapali-motorola-vantage.dtb`; set it to `alor-vantage.dtb` to boot the
vendor-derived tree instead). Following the upstream
`fdt-handoff.yaml` binding, the built-in tree carries:

```
chosen {
	fdt-handoff {
		stock-compatible = "qcom,alor", "qcom,molokai";
		keep-initrd;
	};
};
```

When the bootloader passes a tree whose root compatible matches one of
the `stock-compatible` strings, the kernel keeps its memory map, reserved
regions and initrd but boots with the built-in tree instead, so
`fastboot boot` tests the real device tree without writing any partition.
Add `hr.nohandoff=1` to the command line to skip the handoff and boot with
the bootloader's vendor tree (used to compare stock-DTB vs built-in-DTB
behaviour with the same kernel image).

## Bring-up self-recovery image

`configs/vantage_bringup_defconfig` builds a kernel for unattended testing:
the command line is compiled in with `CONFIG_CMDLINE_FORCE=y` (the
bootloader's command line is ignored), so the safety switches cannot be
lost when an image is started with `fastboot boot`:

```
console=ttynull console=tty0 fbcon=map:0 qcom_geni_serial.con_enabled=0
hr.usb=1 initcall_blacklist=arm_smmu_init panic=10 panic_after=60
pstore.compress=none pstore.kmsg_bytes=131072 printk.devkmsg=on
firmware_class.path=/vendor/firmware_mnt/image
```

`CONFIG_ARM64_FDT_HANDOFF=y` with
`CONFIG_ARM64_FDT_HANDOFF_DTB="kaanapali-motorola-vantage.dtb"` is enabled,
so the embedded board DTB is handed off when the bootloader's root
compatible matches. `CONFIG_PANIC_ON_OOPS=y`, `CONFIG_PANIC_TIMEOUT=10` and
the soft/hard lockup and hung-task panic defaults are compiled in; SukiSU
Nova v3.0.0 is built in (`CONFIG_KSU=y`).

```sh
BRINGUP=1 CONFIG_FILE=$PWD/configs/vantage_bringup_defconfig \
  ./scripts/build.sh /path/to/linux-7.4 r0
```

`BRINGUP=1` also applies `patches/0006-pstore-ram-early-init.patch`, which
probes the DT `ramoops` node from `pure_initcall` instead of waiting for
`of_platform_default_populate_init()` (`arch_initcall_sync`). That lets
pstore capture crashes inside `core_initcall` (e.g. the RPMh probe).

## USB console (`hr.usb`)

With `hr.usb=1` on the command line the initramfs mounts configfs and binds
a USB ACM gadget to the first UDC, which shows up as `ttyGS0` on the host
(115200 8N1). It needs `CONFIG_USB_CONFIGFS`, `CONFIG_USB_CONFIGFS_ACM`,
dwc3 and the QMP/eUSB2 PHYs. This is the replacement for a UART when
bringing the board up.

Note: the ramdisk actually used by `fastboot boot` is the one in
`init_boot`, so this only works once our initramfs is in `init_boot_a`
(stock `init_boot_ksu.img` kept for rollback).

## Running our own initramfs (needed for a shell)

`fastboot boot` only replaces the kernel; the ramdisk comes from
`init_boot` (stock Android). To run our initramfs, write it to the inactive
or active `init_boot` slot and keep the stock image for rollback:

```sh
# our ramdisk (no kernel inside)
python3 scripts/bootimg.py pack-boot --ramdisk out/initramfs.cpio.gz \
	-o out/init_boot_port.img

fastboot flash init_boot_a out/init_boot_port.img
fastboot boot out/boot-stockdtb-rsc.img      # or a handoff image

# rollback (stock rooted init_boot)
fastboot flash init_boot_a /path/to/fw_vantage/init_boot_working_20261223.img
```

`init_boot` holds no user data; `init_boot_working_20261223.img` is the
stock Android 17 + SukiSU Nova v3.0.0 baseline the phone boots today
(`init_boot_ksu.img` is an older rooted rollback). Do not write `init_boot`
without confirming the offline recovery path first; prefer `fastboot boot`.

## Recovery

Read `docs/RECOVERY.md` first. In short: `fastboot boot` writes nothing and
a 10-15 s Power long-press always returns to stock Android; adb comes back
on `192.168.10.100:47293` (wired adb is broken on this unit).

## What success looks like

In the pstore log, after the ICC/RPMh lines, the next meaningful markers are:

1. `qnoc-alor` / `interconnect` providers register (no `-517`),
2. `ufshc` probes: `ufshcd` messages, `scsi host` and a `sda`-like disk,
3. our initramfs runs: `HR_INIT_REACHED` in the log (also proves the
   ramdisk came from `init_boot`),
4. for the panic image, a clean panic with the log stored (record present
   in `/sys/fs/pstore` after the next Android boot).

`scripts/pstore_report.sh` prints exactly these lines for a dump.
