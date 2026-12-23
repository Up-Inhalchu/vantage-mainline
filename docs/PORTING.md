# Porting notes (ALOR / Molokai / vantage)

Current state lives in `docs/STATUS.md`; this file explains how the pieces
fit and what is still missing.

## Naming

| Vendor name | Mainline name |
|---|---|
| SM8845 / ALOR | **Molokai** (`qcom,molokai`), derivative of Kaanapali (SM8850) |
| vendor platform `canoe` | Kaanapali family in mainline |
| `qcom,alor-qrd` board | `motorola,vantage` |
| BOE `ili97680A` panel | no upstream name; driver `panel-boe-ili97680a` |

The upstream series (`docs/UPSTREAM_SERIES.md`) describes the SoC as
Kaanapali-derived, so the board device tree builds on `kaanapali.dtsi` and
overrides what Molokai changes.

## Two layers in the tree

1. **Upstream backports** - Kaanapali/Molokai device tree and drivers:
   `molokai.c` (ICC), `pinctrl-molokai.c`, Molokai deltas in
   `gpucc-kaanapali.c`, Adreno 829 catalogue entry, socinfo/UBWC/pd-mapper
   entries, `kaanapali-motorola-vantage.dts`.
2. **Vendor-derived fallback** - the first port built from Motorola's
   `kernel-msm` (`alor.dtsi`, `gcc-alor.c`, `pinctrl-alor.c`, `alor.c` ICC,
   `rpmh-regulator-alor.c`). Kept so the vendor route can still be booted
   (`CONFIG_ARM64_FDT_HANDOFF_DTB="alor-vantage.dtb"`), but the upstream
   route is the deliverable.

## Boot chain

- Bootloader boots only its own vendor DTB. `ARM64_FDT_HANDOFF` lets the
  kernel keep the bootloader memory map/reservations/initrd and boot the
  built-in tree instead, so `fastboot boot` tests the real device tree
  without writing partitions.
- The bootloader still supplies the ramdisk from the active `init_boot`
  (the boot.img ramdisk is ignored), but the kernel can run a diagnostic
  init without modifying `init_boot` at all: embed `/hr_init` in the kernel
  built-in initramfs and boot with `rdinit=/hr_init` (`ZEROWRITE=1`).
  Stock `init_boot_a` stays untouched.

## Subsystems

| Area | State |
|---|---|
| CPU / CPUfreq | SCMI perf over CPUCP mailbox, OPP from firmware |
| RPMh RSC / clocks / regulators | working binding (vendor `drv@N` fallback for the stock DTB) |
| TLMM | Molokai driver, 206 GPIOs |
| Interconnect | Molokai provider, `aggre1/aggre2` split, QoS offsets |
| UFS / ICE / PHY | generic UFS host + Canoe QMP PHY + OPP table |
| USB | dwc3 + QMP combo + eUSB2 repeater + pmic-glink role switch |
| Display | Kaanapali DPU/DSI0/DSI1 + ILI97680A panel driver (DSC 1.2) |
| Touch | Goodix Berlin GT9916 on SPI4 |
| GPU | Adreno 829 catalogue + GPUCC + OPP; firmware must be extracted |
| Audio | WCD939x in vendor; mainline has WCD939X SDW only - needs work |
| Camera | ISP680 downstream - not started |
| Video | Iris in mainline for sm8750 - to be checked against ALOR |
| Charging UI | pmic-glink + SoCCP remoteproc built, untested |

## Known hazards

- **pstore is single-record**: one crash record, consumed/overwritten each
  boot. Pull it before the next test (`scripts/next-test.sh` does that).
- **Stock DTB needs the RPMh fallback**: the vendor tree keeps
  `qcom,tcs-config` in `drv@N/channel@0`; mainline-only trees have it flat.
- **DSC PPS**: the vendor init contains a 0x81 payload whose layout is
  vendor specific; the driver currently programs the known fields
  (10 bpc, 8 bpp, 632x20 slices, block prediction, vendor quant limits and
  buffer thresholds) and lets DRM build the PPS. Verify on hardware.
- **CoreSight is fused off** on production phones; keep those nodes
  disabled or the kernel takes a synchronous abort.
