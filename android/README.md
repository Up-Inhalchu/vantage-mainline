# Android userspace for the mainline kernel

This directory carries the Android-side changes needed once the mainline
kernel boots on the vantage.

## Stack (agreed direction: msm + Freedreno + Turnip + minigbm)

| Layer | Component | Source |
|---|---|---|
| Kernel GPU | `drm/msm` + `adreno` (A8xx) | mainline 7.4 |
| Kernel display | `drm/msm` DPU + DSI | mainline 7.4 (ALOR support needed) |
| Gralloc | **minigbm** (gbm_gralloc) | `platform/external/minigbm` |
| Composer | **drm_hwcomposer** | `platform/external/drm_hwcomposer` |
| Vulkan | **Turnip** | Mesa (`-Dvulkan-drivers=freedreno`) |
| OpenGL ES | **Freedreno** | Mesa (`-Dgallium-drivers=freedreno`) |
| libdrm | `libdrm_msm` | `platform/external/libdrm` |

Ron's caveat is correct: stock Android's gralloc and HWComposer are vendor
blobs written against `kgsl` and the downstream `sde` display driver. They
cannot talk to mainline `drm/msm`. The stock ROM therefore cannot be kept
as-is; a source-built Android (AOSP / LineageOS) is required.

## Hard dependencies before any of this can run

1. The mainline kernel boots on the phone (see `docs/BOOT_TEST.md`).
2. Display: ALOR DPU/DSI support + ILI97680A panel driver.
   - No `dispcc-alor` source is published by Motorola.
3. GPU: `gpucc-alor` (not published) + A8xx chip-id match + GMU/Zap
   firmware extracted from the stock image.
4. Then: build Android with the device tree in `device-vantage/`.

## Order of work

1. Kernel boots with UART console.
2. UFS rootfs / initramfs works.
3. Display panel lights up (`drm/msm` + panel driver).
4. GPU probes (`/dev/dri/renderD128`, `msm` + A8xx).
5. Android userspace: minigbm + drm_hwcomposer + Mesa.
6. Only then: performance/thermal tuning.

## Device tree

`device-vantage/` is a LineageOS-style device tree skeleton. It is kept
minimal on purpose: values that depend on the panel, GPU and partition
layout must come from the running mainline kernel, not from guesses.
