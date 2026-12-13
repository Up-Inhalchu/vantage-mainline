# Motorola Signature (vantage) - mainline DRM userspace
#
# Kernel: prebuilt mainline Image + alor-vantage.dtb (see this repo).
# Userspace graphics: minigbm gralloc + drm_hwcomposer + Mesa (Turnip/Freedreno).

DEVICE_PATH := device/motorola/vantage

# Kernel
BOARD_KERNEL_CMDLINE := console=ttyMSM0,115200n8 earlycon
BOARD_BOOT_HEADER_VERSION := 4
BOARD_MKBOOTIMG_ARGS := --header_version $(BOARD_BOOT_HEADER_VERSION)
TARGET_KERNEL_SOURCE := external/vantage-mainline

# Graphics: mainline DRM instead of the vendor display/GPU HALs
TARGET_USES_DRM_HWCOMPOSER := true
TARGET_USES_MINIGBM := true
TARGET_USES_VULKAN := true
BOARD_USES_DRM_GRALLOC := true

# 64-bit only SoC
TARGET_SUPPORTS_64_BIT_APPS := true
TARGET_SUPPORTS_32_BIT_APPS := false

PRODUCT_PACKAGES += \
    libdrm \
    libdrm_msm \
    gralloc.default \
    hwcomposer.drm \
    vulkan.freedreno \
    libGLES_mesa

PRODUCT_COPY_FILES += \
    $(DEVICE_PATH)/ueventd/ueventd.vantage.rc:$(TARGET_COPY_OUT_VENDOR)/etc/ueventd.rc

DEVICE_MANIFEST_FILE := $(DEVICE_PATH)/manifest.xml
