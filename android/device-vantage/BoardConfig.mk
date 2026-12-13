# Motorola Signature (vantage / SM8845 ALOR)
TARGET_ARCH := arm64
TARGET_ARCH_VARIANT := armv9-a
TARGET_CPU_ABI := arm64-v8a
TARGET_CPU_VARIANT := generic

TARGET_BOARD_PLATFORM := alor
TARGET_BOOTLOADER_BOARD_NAME := vantage

# Mainline kernel, GKI-style boot header v4 (A/B, vendor_boot)
BOARD_KERNEL_IMAGE_NAME := Image
BOARD_KERNEL_HEADER_VERSION := 4
BOARD_BOOTIMG_HEADER_VERSION := 4
BOARD_MKBOOTIMG_ARGS += --header_version $(BOARD_BOOTIMG_HEADER_VERSION)
BOARD_VENDOR_BOOT_ARGS += --header_version 4

# Android 17 / dynamic partitions
# The super partition is 7602176 * 4096 = 31138512896 bytes on the device.
# Group name and per-partition sizes must be taken from the stock metadata
# with: scripts/super_extract.py list fw_vantage/super.img_sparsechunk.*
BOARD_SUPER_PARTITION_SIZE := 31138512896
BOARD_SUPER_PARTITION_GROUPS := qti_dynamic_partitions
BOARD_QTI_DYNAMIC_PARTITIONS_SIZE := 31121801216  # super - 2 * metadata_max_size
BOARD_QTI_DYNAMIC_PARTITIONS_PARTITION_LIST := system vendor product system_ext odm vendor_dlkm system_dlkm
BOARD_USES_METADATA_PARTITION := true

BOARD_AVB_ENABLE := false
