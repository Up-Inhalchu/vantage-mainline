# Upstream Molokai / Motorola Signature series

The device is being upstreamed by Venkat Yadlapati:

> `Add support for the Qualcomm Molokai (SM8845) and the Motorola Signature`

- Motorola Signature = `motorola,vantage`, SoC = `qcom,molokai` (SM8845)
- Mainline family: **Molokai**, derived from **Kaanapali (SM8850)**.
  (The vendor software platform string is `canoe`; that is not the
  mainline SoC family.)
- Latest seen version: **v5**, 2026-11-27 (in review)
- Reported hardware status: boots postmarketOS from UFS, USB networking,
  keys, battery and USB power supplies working. Display/audio/DSPs/thermal
  still to come.

## Series content (v5, 11 patches)

| # | Patch |
|---|---|
| 1 | soc: qcom: socinfo: Define the SM8845 SoC ID (`QCOM_ID_SM8845` = 685) |
| 2 | soc: qcom: socinfo: Add SM8845 SoC ID |
| 3 | dt-bindings: interrupt-controller: qcom,pdc: Document Molokai PDC |
| 4 | soc: qcom: ubwc: Add config for Molokai (UBWC 6.0, hbb 16) |
| 5 | soc: qcom: pd-mapper: Add support for Molokai |
| 6 | dt-bindings: arm: qcom-soc: Extend pattern for Molokai |
| 7 | dt-bindings: arm: qcom: Document Molokai and the Motorola Signature |
| 8 | arm64: dts: qcom: kaanapali: Add the second DSI controller and PHY |
| 9 | arm64: dts: qcom: Add Molokai (SM8845) SoC dtsi (`molokai.dtsi`) |
| 10 | arm64: dts: qcom: molokai: Describe the Adreno 829 GPU |
| 11 | arm64: dts: qcom: Add Motorola Signature (vantage) (`molokai-motorola-vantage.dts`) |

## Required prerequisite series

The v5 cover letter lists these dependencies:

- Molokai TLMM (`20261116-molokai-tlmm-...`, v5)
- Molokai GPU clock controller (`20261116-molokai-gpucc-...`, v2)
- Adreno 829 GPU support (`20261116-molokai-a829-...`, v2)
- Molokai interconnect providers (`20261127-molokai-icc-...`, v1)
- Krzysztof's series moving new SoC IDs from DT bindings to the socinfo header

## What the vantage DTS says about the hardware

From v4 of patch 11 (full text):

- UFS reset on TLMM GPIO 205; `vcc` = L17B, `vccq` = L3F,
  PHY `vdda-phy` = L1I, `vdda-pll` = L2F
- USB HS PHY `vdd` = L3I, `vdda12` = L2F; QMP combo PHY `vdda-phy` = L2I,
  `vdda-pll` = L2F; eUSB2 repeater on PMIH0108
- Keys: volume up = PM8550 GPIO 6, AI key = TLMM 124, volume down =
  PMK8550 RESIN
- PMICs on SPMI bus 0: PMK8550 (SID 0), PM8550 (SID 1), PM8550VE,
  PMIH0108 (SID 7)
- RPMh regulators via the mainline per-PMIC containers
  (`qcom,pm8550-rpmh-regulators`, `qcom,pm8550ve-rpmh-regulators`)
- reserved-memory map matches the firmware (ramoops at `0xae000000`,
  cmd-db at `0x81c60000`, ...)
- splash framebuffer at `0xfc800000` (1264x2780)
- CoreSight blocks disabled on production phones

## linux-next status (2026-12-11, b9e6e52465c9)

Already merged in linux-next:

- Molokai TLMM (`drivers/pinctrl/qcom/pinctrl-molokai.c`)
- Molokai GPU clock controller (`gpucc-kaanapali.c`, `qcom,molokai-gpucc`)
- Adreno 829 (`a8xx_catalog.c`, chip id `0x44030a00`, `adreno_is_a829()`)

Not yet in linux-next:

- the Molokai interconnect providers
- the Molokai/vantage DTS series itself

`dts/upstream/kaanapali-motorola-vantage.dts` is the official vantage DTS
adapted to `kaanapali.dtsi`; it compiles cleanly in linux-next and is used
for the first mainline-next boot test until the full Molokai series lands.

## Backport to 7.4 (this repository)

Done in the `vantage-mainline` 7.4 tree:

- `pinctrl-molokai.c` (TLMM) + Kconfig/Makefile
- `gpucc-kaanapali.c`: Molokai PLL0 config, register offsets, compatible
- `socinfo`: `QCOM_ID_SM8845` (685) in `qcom,ids.h` + soc_id table
- `ubwc_config.c`, `qcom_pd_mapper.c`: Molokai entries
- `kaanapali-motorola-vantage.dts`: the official board DTS on
  `kaanapali.dtsi`, with the Molokai TLMM override and UART7 console

- Adreno 829 catalog entry (chip id `0x44030a00`, `a829_nonctxt_regs`,
  `kaanapali_protect`), `adreno_is_a829()` and the GMU RSC bitmask change

- Molokai interconnect providers (`molokai.c` from the ICC v2 series,
  binding + header), compiled as `CONFIG_INTERCONNECT_QCOM_MOLOKAI=y`

Backported for 7.4 display/GPU bring-up (built, hardware test pending):

- `drm/msm/dsi/phy`: power up the digital top before starting the 7nm PLL
  (`DIGTOP_PWRDN_B` with the PLL bias) — fixes the Molokai/DSI1 PLL lock
  failure and orphan clock reparent warnings
- `drm/msm/a6xx`: fall back from GMxC to MX when `gmxc.lvl` has no levels
  in the command DB — fixes the Adreno 829 GMU hang on the first
  `HFI_H2F_MSG_GX_BW_PERF_VOTE`
- Board DSI1 supplies from the stock DTB: `vdda` = L2F 1.2V, `vdds` =
  L2I 0.9V
- `rpmhpd` gfx/gmxc sync_state clamp exception is already present in the
  7.4 base

The previous pending items are covered: `qcom,adreno-gmu-829.0` is not
needed on 7.4 (the catalog selects the GMU chip id), and the ILI97680A
panel driver + DSI1 are in `overlay/`.

## Consequence for this repository

Our hand-built DTS and vendor-driver ports (ALOR GCC/TLMM/ICC/RPMh
regulator from `kernel-msm`) were derived from the vendor tree and are
**superseded** by this upstream path. Keep them as a fallback and as
documentation of the vendor side, but new work should follow the upstream
series on top of `kaanapali.dtsi`.

## Sources

- kernelthread series page:
  https://kernelthread.org/series/20261116-molokai-soc-6ff9b295c2f3?v=5
- v4 vantage DTS message:
  https://lkml.iu.edu/2611.2/21382.html
- v5 molokai.dtsi message:
  https://kernelthread.org/m/20261128-molokai-soc-v5-9-144801dfad7f@yahoo.com
