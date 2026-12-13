# ALOR / vantage mainline porting matrix

> **Pivot (2026-12)**: the device is being upstreamed as `motorola,vantage`
> on `qcom,molokai` (Kaanapali derivative). See `docs/UPSTREAM_SERIES.md`.
> The vendor-based ports below remain a fallback; new work follows upstream.

Sources:

- Base DTB inside stock `vendor_boot.img`: `dts/vendor_boot.dts`
  - root: `compatible = "qcom,alor"`,
    model: `Qualcomm Technologies, Inc. Alor SoC`
- Board overlay inside stock `dtbo.img`: `dts/dtbo_0.dts`
  - root: `model = "vantage"`,
    `compatible = "qcom,alor-qrd", "qcom,alor", "qcom,qrd"`
- Motorola public `kernel-msm`, branch `android-17-release-a171wvh.21-16-16`
  - `drivers/clk/qcom/gcc-alor.c`
  - `drivers/pinctrl/qcom/pinctrl-alor.c`
  - `drivers/interconnect/qcom/alor.c`
  - `drivers/clk/qcom/camcc-alor.c`
  - `include/dt-bindings/clock/qcom,alor-gcc.h`
- Mainline Linux 7.4-rc6 `sm8750` / `sm8650` drivers are references only;
  they are not drop-in compatible.
- Motorola `kernel-devicetree`, branch `android-17-release-a171wwh.15-43`:
  the real `alor-vantage-*` DTS source, imported under
  `dts/vendor-source/`.
- Motorola `kernel-common`, branch `android-17-release-a171wwh.15-43`:
  Linux 6.12.58, used **only as a behavioral reference**. No 6.12 kernel is
  built by this project.

## Subsystems

| Subsystem | Vendor node / driver | Mainline 7.4 | Status |
|---|---|---|---|
| Scheduler | N/A | CachyOS PRJC, PDS | **compiled** |
| CPU freq | `pdp_scmi_perf` over CPUCP mailbox | SCMI perf + `scmi-cpufreq` | **DTS wired** (perf power domains, no OPP table needed) |
| Device tree | `alor.dtsi` + `alor-vantage.dts` | own bring-up DTS | **compiles** to `alor-vantage.dtb`; stock reserved-memory map imported (cmd-db, smem, firmware, ramoops); CPU idle C4 |
| RPMh RSC | `rsc@18900000`, `qcom,rpmh-rsc` | generic `qcom,rpmh-rsc` | **matches** |
| RPMh clock | `qcom,alor-rpmh-clk` | no alor | **ported**, C*A_E0 resources |
| SPMI arbiter | `qcom,canoe-spmi-pmic-arb` | generic only | **compatible added** |
| GENI debug UART | `qcom,geni-debug-uart` at `a9c000` | supported | **matches** |
| TLMM pinctrl | `pinctrl-alor.c`, `qcom,alor-tlmm` | no alor | **ported, compiled**; vendor QUP/wake extensions removed |
| GCC | `gcc-alor.c`, `qcom,alor-gcc`, `clock-controller@100000` | no alor | **compiled**; vdd-class stubbed, `clk_branch2_hw_ctl_ops` aliased |
| Camera CC | `camcc-alor.c`, `qcom,alor-camcc` | no alor | **disabled**; needs vendor CRM/Taycan PLL framework |
| Display CC | `qcom,alor-dispcc`, `clock-controller@9ba2000` | sm8750 uses `af00000` | not wired |
| TCSR CC | `qcom,canoe-tcsrcc` at `1fd5044` | `qcom,sm8750-tcsr` | **same layout assumed**, wired for UFS qref / USB ref |
| GPU CC | `qcom,alor-gpucc`, `clock-controller@3d90000` | sm8750 same address | not wired |
| Video CC | `qcom,alor-videocc`, `clock-controller@20f0000` | sm8750 uses `aaf0000` | not wired |
| Interconnect | `icc-alor.c`, `qcom,alor-*` | merged provider + ALOR node table | **compiled + DTS wired** (clk_virt/mc_virt/aggre1/config/gem, UFS/USB votes); boot test pending |
| SMMU | `qcom,qsmmu-v500` at `15000000` | no qsmmu-v500 upstream | **blocked**; not needed for first boot |
| UFS host | `ufshc@1d84000`, `qcom,ufshc` | generic `qcom,ufshc` | **matches**; DTS node added |
| UFS PHY | `qcom,ufs-phy-qmp-v4-canoe` | Canoe QMP v4 | **compatible added**; DTS node added |
| USB | `ssusb@a600000`, `dwc3@a600000` | `dwc3-qcom` / QMP | **DTS wired** with sm8750 compatibles; PHY tuning untested |
| PMIC | PMK8850, PM8550, PM8550VE, PM8010, PMR735D, PMIH010x | mostly supported | **DTS nodes added** (PON/RTC/GPIO/temp-alarm) |
| RPMh regulators | `qcom,rpmh-vrm/arc-regulator` | per-PMIC container only | **ported** as `rpmh-regulator-alor`, compiled |
| Display | `qcom,sde-kms`, DSI v2.10 / PHY v7.2 | downstream sde vs mainline msm/dpu | not wired |
| Panel | `qcom,mdss_dsi_mot_boe_ili97680A_678_1264x2780_dsc_cmd_v1..v4` | none | new panel driver/DT needed |
| Audio | WCD939x / WCD9378 / WCD937x, LPASS | partial support | not wired |
| Camera | downstream CSID/CCI | partial support | not wired |
| GPU | `qcom,kgsl-3d0@3d00000` (A8xx) | `drm/msm` + `adreno` a8xx exists | not wired; plan: `docs/GPU.md` |

## Known blockers

1. **vdd-class** (resolved)
   The vendor `vdd-class.c` is now compiled into the tree and
   `qcom_cc_really_probe()` calls `clk_regulator_init()` +
   `clk_vdd_proxy_vote()` when a clock controller declares regulators.
   `gcc-alor` supplies `vdd_cx`/`vdd_mx` from the RPMh ARC regulators.

2. **Clock ops**
   `clk_branch2_hw_ctl_ops` is currently aliased to `clk_branch2_ops`.
   If UFS/PCIe clock gating misbehaves, the vendor hw_ctl logic from
   `clk-branch.c` must be ported.

3. **Interconnect**
   The ALOR node table, `qnoc-qos` and multi-voter support are now merged
   into the 7.4 provider for this device. This is a device-specific
   extension; it has not been exercised on hardware yet.

4. **Display**
   The vendor tree uses downstream `sde-kms`; mainline uses `msm`/`dpu`.
   The DTS cannot be shared. New DPU/DSI/panel nodes are required.

5. **Camera CC / CRM**
   `camcc-alor.c` depends on the vendor CRM (clock resource manager) and
   Taycan PLL ops. These do not exist in 7.4; the driver is disabled and kept
   as a reference.

6. **Device tree**
   A bring-up DTS now exists: `arch/arm64/boot/dts/qcom/alor.dtsi` and
   `alor-vantage.dts` (cpus/psci/GIC/timer, TLMM, GCC, RPMh RSC + rpmhcc,
   PDC, SPMI arbiter, debug UART, UFS + PHY, RPMh regulators). It compiles
   to `alor-vantage.dtb`. Further nodes (USB, interconnect consumers,
   display, ...) are added incrementally.

## Next steps

2. Bring up UFS + UFS PHY (initramfs).
3. Bring up GENI UART (earlycon/console for blind debugging).
4. Bring up USB DWC3/QMP (adb/serial).
5. Bring up PMIC/SPMI/RPMh regulators (vendor binding driver now compiled).
6. Interconnect, or temporary no-op nodes to avoid probe deferral.
7. Display, touch, audio, camera, GPU.
8. Only after all of the above: build a boot image, prefer `fastboot boot`
   if supported, otherwise flash `boot_a` with a stock boot image kept for
   rollback.
