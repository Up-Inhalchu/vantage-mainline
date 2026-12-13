# First mainline boot attempts (2026-12-13)

## Attempt 1: `fastboot boot out/boot.img`

- bootloader (MBM-3.0-vantage_g) **accepted and booted** the image
  (`Sending 'boot.img' OKAY / Booting OKAY`)
- kernel: `7.4.0-rc6-halcyon_rain-aarch64-r1`
- the phone stayed on the mainline kernel (no adb, no fastboot) until a
  forced reboot
- no log was preserved: this image did not panic

## Attempt 2: `fastboot boot out/boot-panic.img`

`hr.panic=1 panic=10`: the init panics on purpose so the kernel keeps its
dmesg in the ramoops record area; Android then saves it as
`SYSTEM_LAST_KMSG` in `/data/system/dropbox`.

Recovered log (mainline kernel):

```
[    0.000000] OF: reserved mem: OVERLAP DETECTED!
[    0.000000] reserved_region@80e00000 (0xd63d0000--0xd6bd0000) overlaps
               with hypervisor_extended_heap_region@D63D0000
[    0.139251] qnoc-alor soc:interconnect@0: failed to register ICC provider: -517
[    0.139385] qnoc-alor soc:interconnect@1: failed to register ICC provider: -517
[    0.1396xx] qnoc-alor 1600000.interconnect: failed to register ICC provider: -517
[    0.139716] qnoc-alor 1500000.interconnect: failed to register ICC provider: -517
[    0.139830] qnoc-alor 31100000.interconnect: failed to register ICC provider: -517
[    0.139925] qnoc-alor 7f40000.interconnect: failed to register ICC provider: -517
[    0.140022] qnoc-alor 7400000.interconnect: failed to register ICC provider: -517
[    0.140128] qnoc-alor 7420000.interconnect: failed to register ICC provider: -517
[    0.140237] qnoc-alor 1780000.interconnect: failed to register ICC provider: -517
[    0.140344] qnoc-alor 260c0000.interconnect: failed to register ICC provider: -517
[    0.140545] qnoc-alor 1680000.interconnect: failed to register ICC provider: -507
[    0.149138] rpmh ...rsc: probe with driver rpmh failed with error -22
```

(The pstore text is partially corrupted by buffer wrap-around; addresses
shown as `9545000` are the garbled `18900000` RSC.)

### Interpretation

- The kernel reaches driver probing (0.14 s) and panics through our init.
- All ALOR ICC providers return `-EPROBE_DEFER` (-517) because they wait
  for the RPMh BCM voters.
- The **RPMh RSC probe fails with -EINVAL (-22)**. That is the root cause.
- This boot used the **stock DTB** (`fastboot boot` does not replace
  vendor_boot): the stock RSC node keeps `qcom,tcs-offset` / `qcom,tcs-config`
  inside a `drv@2` child node, while the mainline `rpmh-rsc` driver expects
  them on the RSC node itself. Hence -EINVAL.

### Fixes applied

- `rpmh-rsc`: accept the vendor `drv@N` child binding (device-specific
  fallback) and ignore vendor-only TCS types such as `FAST_PATH_TCS`.
- Our own DTS already uses the flat mainline binding.

The reserve overlap warning is harmless (two stock regions cover the same
range) and comes from the stock DTB, not from our tree.
