# GPU stack decision (ALOR / vantage)

The stock DTB describes the GPU as:

```
compatible = "qcom,adreno-gpu-gen8-9-0", "qcom,kgsl-3d0";
reg = <0x3d00000 0x40000>, <0x3d50000 0x10000>,
      <0x3d61000 0x3000>, <0x3d9e000 0x2000>;
qcom,ubwc-mode = <6>;
```

So this is an Adreno A8xx-generation GPU (8 shader processors,
"gpuss-0".."gpuss-7"), with the GPU clock controller at `3d90000`.

Measured on the device: **Adreno 829**, max 1.15 GHz, available
frequencies (MHz): 1150 1075 1025 975 891 795 732 714 660 589 496 403 301 195.

## Options

| Stack | Kernel | Userspace | Notes |
|---|---|---|---|
| Downstream | `kgsl` (`drivers/gpu/msm`) | Qualcomm Adreno blobs | Stock Android only; not mainline, cannot be used with 7.4 |
| Mainline | `drm/msm` + `adreno` (`freedreno` kernel side) | Mesa **Freedreno** (GL/GLES) + **Turnip** (Vulkan) + libdrm | Target for this project |
| Hybrid | `drm/msm` | vendor blobs | Not possible: the vendor blobs speak the kgsl ioctl ABI, not DRM/MSM |

## Decision

Use the mainline stack: **msm (kernel) + Freedreno + Turnip (Mesa)**.

Status update: Adreno 829 support (`compatible = "qcom,adreno-44030a00"`,
GMU `qcom,adreno-gmu-829.0`) and the Molokai GPUCC are already being posted
upstream in dedicated series (see `docs/UPSTREAM_SERIES.md`). Follow those
instead of writing a GPUCC from scratch.

Why:

- it is the only stack that works with a mainline 7.4 kernel;
- 7.4 already has `a8xx_gpu.c` / `a8xx_catalog.c`, so the A8xx family is
  supported in principle;
- Freedreno and Turnip are open, so they can be fixed for this GPU instead
  of being stuck on a blob.

## What is still needed

1. Port `gpucc-alor` (GPU clock controller, `3d90000`) and add it to DTS.
2. Add the `gpu@3d00000` node with:
   - `compatible = "qcom,adreno-...";` matching the real chip ID
     (read `RBBM_PATCH_RELEASE`/chip id on hardware),
   - GPUCC clocks/resets/power domains,
   - `iommus` for the Adreno SMMU (`3da0000`),
   - `operating-points-v2` from the stock power levels,
   - `qcom,gmu`, zap-shader firmware from the stock firmware.
3. Firmware: `a8xx_gmu.bin`, `a8xx_sqe.fw`, `a8xx_zap.mbn` equivalents must
   be extracted from the stock image and accepted by the mainline firmware
   loader names.
4. Once `/dev/dri/card0` exists: build Mesa with Freedreno + Turnip and test.

## Firmware

The mainline adreno driver asks for `gen80900_gmu.bin`, `gen80900_sqe.fw`,
`gen80900_aqe.fw` and (for zap) `gen80900_zap.mbn` on the Adreno 829 (see
`a8xx_catalog.c`). `scripts/build.sh` embeds them automatically with
`ZEROWRITE=1` from `../fw_vantage/firmware` (or `GPU_FW_DIR`).

**Use the OEM-signed zap shader**: the stock system has two copies of
`gen80900_zap.mbn`. `/vendor/firmware/gen80900_zap.mbn` is test-signed and
the production TZ rejects it during PAS init (`adreno 3d00000.gpu: error
-22 initializing firmware gen80900_zap.mbn`; hypervisor log `pil_init_image_to_tz
[300045]`). The copy Android actually loads is
`/vendor/firmware_mnt/image/gen80900_zap.mbn` (OEM-signed). `fetch_firmware.sh
--from-device` now pulls from `firmware_mnt/image` first.

Status (2026-12-24): the first GPU probe reached `Loaded GMU firmware
v5.3.25` but then timed out on `HFI_H2F_MSG_GX_BW_PERF_VOTE` and `GMU OOB
set GPU_SET`. Root cause: Molokai's command DB lists `gmxc.lvl` with no
levels, so the GX votes were never built; the pending upstream patch that
falls back to `mx.lvl` (plus the 7nm DSI PHY digital-top power-on fix) is
backported in `overlay/` and built into the latest zero-write image,
pending hardware verification.

The stock vendor partition contains exactly:

```
/firmware/gen80900_gmu.bin
/firmware/gen80900_sqe.fw
/firmware/gen80900_aqe.fw
/firmware/gen80900_zap.mbn
/firmware/venus_*.mbn, vpu20_1v.mbn, vpu30_4v.mbn   (video)
/firmware/CAMERA_ICP.*                              (camera)
/firmware/wlan/                                     (WLAN/BT)
```

Two ways to get them:

```sh
# from the running phone (simplest; firmware is lz4-compressed in EROFS)
./scripts/fetch_firmware.sh --from-device

# from the stock zip (needs a decompressing EROFS reader; names/paths are
# already aligned in the script)
./scripts/fetch_firmware.sh /path/to/XT2603-*.zip
```

The script extracts `super.img_sparsechunk.*` from the zip and copies the
files it finds in `/vendor/firmware_mnt/image` into `./firmware/`. Install
them as `/lib/firmware/` files (or into the initramfs) for the GPU to probe.
