# Motorola Signature (vantage / SM8845 ALOR), mainline kernel + DRM userspace
$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/full_base_telephony.mk)
$(call inherit-product, device/motorola/vantage/device.mk)

PRODUCT_NAME := lineage_vantage
PRODUCT_DEVICE := vantage
PRODUCT_BRAND := motorola
PRODUCT_MODEL := Signature
PRODUCT_MANUFACTURER := motorola
