# Firmware alignment with the stock package

Inspected: `vendor_a` from `super.img` of the A171SWVH.21-16-16-2 package
(EROFS, lz4-compressed files) plus the package file list.

## What the mainline drivers ask for

| Driver | Name | In the vendor partition |
|---|---|---|
| `a8xx_catalog` (Adreno 829) | `gen80900_gmu.bin` | `/firmware/gen80900_gmu.bin` |
| | `gen80900_sqe.fw` | `/firmware/gen80900_sqe.fw` |
| | `gen80900_aqe.fw` | `/firmware/gen80900_aqe.fw` |
| | `gen80900_zap.mbn` | `/firmware/gen80900_zap.mbn` |
| iris (video) | `vpu*_*.mbn` / `venus_*` | `/firmware/vpu20_1v.mbn`, `vpu30_4v.mbn`, `vpu40_*`, `venus_*` |
| camss/ICP | ICP firmware | `/firmware/CAMERA_ICP.*` (2 images, .b00..), `CAMERA_ICP.elf/mbn/mdt` |
| ath12k (WCN) | board/cfg files | `/firmware/wlan/qca_cld/peach_v2/` (`WCNSS_qcom_cfg.ini`, `WCNSS_cfg_moto_overlay.ini`, `wlan_mac.bin`) |
| kgsl-era GPU microcode | KBC/KSQ | `/gpu/kbc/` (not used by mainline) |

`gen80900_zap.mbn` was added to the A829 catalogue entry
(`.zapfw = "gen80900_zap.mbn"`), matching the vendor file name.

## What is NOT in the vendor partition

- ADSP/CDSP firmware (`adsp.*`, `cdsp.*`, `modem.*`): on this device
  `/vendor/firmware_mnt` is the **modem partition** (`sdd31`), so the DSP
  images live there, not in `vendor_a`. They were pulled from the phone's
  root shell into `fw_vantage/firmware/dsp/` (93 files, 91 MB).
  `/vendor/dsp` (partition `dsp_a`, ext4) only holds audio modules
  (`adsp/*.so`, `cdsp/*.so`), not the remoteproc images.
- Touch controller firmware: none in `/firmware`; the GT9916 firmware is
  likely flashed by the vendor driver at runtime.

## Two fetch routes

```sh
# easiest: from the running phone (files are lz4-compressed in EROFS)
./scripts/fetch_firmware.sh --from-device

# from the stock firmware zip (names/paths already aligned in the script;
# extraction of lz4-compressed EROFS files is not implemented yet, so this
# currently only works for uncompressed files)
./scripts/fetch_firmware.sh /path/to/XT2603-*.zip
```

Firmware is proprietary and is not stored in this repository.
