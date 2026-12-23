# Upstream (Linus) coverage for vantage / ALOR

Checked against:

- local Linux **7.4 final** tree
- `torvalds/linux` code search on GitHub
- Motorola `kernel-common` 6.12.58 as a behavioral reference

## What upstream has

| Area | Upstream status |
|---|---|
| `sm8845` / `alor` SoC | **not present** |
| `vantage` board | **not present** |
| `boe_ili97680A` panel | **not present** |
| RPMh RSC / RPMh clock framework | present (`qcom,rpmh-rsc`, `clk-rpmh`) |
| SPMI PMIC arbiter | present (`qcom,spmi-pmic-arb`), no Canoe compatible |
| GENI serial | present (`qcom,geni-debug-uart`) |
| UFS host | present (generic `qcom,ufshc`) |
| UFS QMP PHY | present for sm8750; no Canoe compatible upstream |
| DWC3 / QMP USB | present |
| GCC / TLMM / interconnect drivers | present for sm8650/sm8750, **not for ALOR** |
| Display (DPU/DSI) | present for sm8750, downstream `sde-kms` is not upstream |

Motorola upstream DTS files are for older platforms
(`msm8916-motorola-*`, `sm7325-motorola-dubai-*`, ...), not vantage.

## Consequence

The board description and the ALOR-specific clock/pinctrl/interconnect data
must come from Motorola's open-source trees:

- `kernel-devicetree`, branch `android-17-release-a171wwh.15-43`
  - real `alor-vantage-*` DTS source
- `kernel-msm`, branch `android-17-release-a171wvh.21-16-16`
  - ALOR GCC, TLMM, ICC, CAMCC drivers
- `kernel-common`, branch `android-17-release-a171wwh.15-43`
  - Linux 6.12.58 reference only; this project does not build it

Mainline 7.4 is still the target. Upstream drivers are reused wherever the
hardware block is compatible; ALOR-specific glue is ported on top.
