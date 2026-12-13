# Verified device facts (vantage XT2603-1)

Collected from `fastboot getvar all` and a rooted on-device dump.
These are measured values, not vendor DTS guesses.

## SoC

| Item | Value |
|---|---|
| SoC | SM8845 v1.0 |
| `ro.board.platform` | `canoe` |
| `ro.boot.hardware` | `qcom` |
| chip id | `0000047BF41E75F7` |
| secure boot | yes (production), `flashing_unlocked:SDP` |
| verity | disabled |

`ro.board.platform = canoe` is the vendor software platform name. The
mainline family is **Molokai** (`qcom,molokai`), a derivative of
**Kaanapali (SM8850)** - see `docs/UPSTREAM_SERIES.md`. Early work here used
`sm8750` as a reference because of the vendor platform string; the upstream
series is the authoritative description.

## CPU

- 8 cores, Qualcomm **Oryon** (implementer `0x51`, part `0x002`)
- SVE2 / SME capable
- cluster 0: CPUs 0-5, max **3.3216 GHz**
- cluster 1: CPUs 6-7, max **3.8016 GHz**
- mainline compatible: no exact Oryon match for this part; keep the
  generic `arm,armv8` until the exact `qcom,oryon-*` variant is known

## Memory

- 16 GB Samsung LPDDR5, 4 channels
- `MemTotal` 15593320 kB

## Storage

- 512 GB Micron `MT512GBGBB4U41` UFS, logical block size 4096
- UFS LUN 1 holds `boot` / `vendor_boot` / `init_boot`
- `userdata` = `/dev/block/sde37`, `metadata` = `sde13`
- `super` = `sde36` (3712 MiB in the GPT view)

## GPU

- **Adreno 829** (A8xx generation)
- max frequency **1.15 GHz**
- available frequencies (MHz):
  1150 1075 1025 975 891 795 732 714 660 589 496 403 301 195
- 8 shader processors (GPU0..GPU7 thermal sensors)

## Display

- BOE `ili97680A`, 1264x2780, DSC CMD, panel v4
- default mode 165 Hz; also 120 / 90 / 82.5 / 60 / 55 / 41.25 / 33 / 30 / 27.5 / 24
- HDR: HLG/HDR10/HDR10+/Dolby, max 1500 nits
- brightness: 16 levels, 3.18 .. 1850 nits
- density 480 dpi

## PMIC / SPMI

- SPMI buses: `spmi-0`, `spmi-1`, `spmi-2`
- devices on bus 0: USID `00 01 03 04 05 06 07 08 0a 0c 0d`
- device on bus 2: USID `07` (`pmih010x`)

## Brightness throttling findings

From `dumpsys display` on the stock ROM:

- `mThermalBrightnessThrottlingDataMapByThrottlingId = {}` - the framework
  brightness throttler has **no** thermal entries
- `mPowerThrottlingDataMapByThrottlingId = {}` - no power throttling
- `thermal-engine-vantage*.conf` contains no brightness/backlight actions
- the thermal HAL does expose a `panel0-backlight` cooling device, and the
  vendor display stack sets `vendor.display.enable_brightness_drm_prop=1`,
  `persist.sys.sf.force_brightness_capability=1`

So the overheat dimming is not in the framework throttler and not in
thermal-engine; it comes from the vendor display/thermal stack or from
battery saver. The reversible on-device script is
`scripts/device/brightness-throttle.sh`.
