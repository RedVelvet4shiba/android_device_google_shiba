$(call inherit-product, $(SRC_TARGET_DIR)/product/core_64_bit_only.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/mainline_system.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/handheld_system_ext.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/telephony_system_ext.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/aosp_product.mk)
$(call inherit-product-if-exists, vendor/shiba-plus/config.mk)
$(call inherit-product, vendor/lineage/config/common_full_phone.mk)

PRODUCT_PACKAGE_OVERLAYS += device/google/shiba/overlay
PRODUCT_ENFORCE_RRO_EXCLUDED_OVERLAYS += device/google/shiba/overlay

PRODUCT_BUILD_RECOVERY_IMAGE := true
PRODUCT_VIRTUAL_AB_OTA := true
PRODUCT_PROPERTY_OVERRIDES += \
    ro.boot.dynamic_partitions=true \
    ro.virtual_ab.enabled=true
PRODUCT_FULL_TREBLE_OVERRIDE := true
PRODUCT_COMPATIBLE_PROPERTY_OVERRIDE := true

PRODUCT_PACKAGES += \
    adbd.recovery \
    shiba_health \
    shiba_bootctl \
    shiba_trust \
    android.hardware.boot@1.1-impl-shiba \
    update_engine_sideload \
    android.hardware.health@2.0-impl-default.recovery \
    cgroups.recovery.json \
    charger.recovery \
    init_second_stage.recovery \
    ld.config.recovery.txt \
    linker.recovery \
    otacerts.recovery \
    recovery \
    shell_and_utilities_recovery \
    watchdogd.recovery \
    fastbootd

PRODUCT_COPY_FILES += \
    external/wpa_supplicant_8/wpa_supplicant/wpa_supplicant_template.conf:system/etc/wifi/wpa_supplicant.conf

PRODUCT_PACKAGES += \
    libapexsupport \
    android.hardware.graphics.mapper@4.0-impl-shiba \
    libshiba_gralloc \
    shiba_keymint \
    shiba_audio \
    libbundlewrapper \
    libreverbwrapper \
    libvisualizer \
    libdownmix \
    libldnhncr \
    libdynproc \
    shiba_sensors \
    shiba_fingerprint \
    wpa_supplicant \
    shiba_thermal \
    shiba_powerstats \
    shiba_bluetooth \
    shiba_camera \
    shiba_radio \
    shiba_allocator \
    shiba_codec2 \
    shiba_c2_launcher \
    shiba_drm \
    shiba_nfc \
    framework_compatibility_matrix.8.xml \
    NfcNci \
    Tag \
    system_ext_file_contexts \
    system_ext_hwservice_contexts \
    system_ext_mac_permissions.xml \
    system_ext_mapping_file \
    system_ext_property_contexts \
    system_ext_seapp_contexts \
    system_ext_sepolicy.cil \
    system_ext_service_contexts

PRODUCT_COPY_FILES += \
    device/google/shiba/init/vendor_apex.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/shiba/vintf/vendor_apex.xml \
    device/google/shiba/init/init.shiba.rc:$(TARGET_COPY_OUT_SYSTEM)/etc/init/init.shiba.rc \
    device/google/shiba/nfc/libnfc-nci.conf:$(TARGET_COPY_OUT_SYSTEM_EXT)/etc/libnfc-nci.conf \
    device/google/shiba/audio/audio_policy_configuration.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/bluetooth_audio_policy_configuration.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/bluetooth_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/audio_policy_volumes.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/audio_policy_volumes.xml \
    frameworks/av/services/audiopolicy/config/default_volume_tables.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/default_volume_tables.xml \
    vendor/lineage/config/permissions/vendor.lineage.biometrics.fingerprint.inscreen.xml:$(TARGET_COPY_OUT_SYSTEM)/etc/permissions/vendor.lineage.biometrics.fingerprint.inscreen.xml \
    device/google/shiba/sepolicy/202604.cil:$(TARGET_COPY_OUT_SYSTEM)/etc/selinux/mapping/202604.cil \
    device/google/shiba/sepolicy/202604.compat.cil:$(TARGET_COPY_OUT_SYSTEM)/etc/selinux/mapping/202604.compat.cil

PRODUCT_NAME := lineage_shiba
PRODUCT_DEVICE := shiba
PRODUCT_BRAND := google
PRODUCT_MODEL := Pixel 8
PRODUCT_MANUFACTURER := Google

TARGET_SCREEN_HEIGHT := 2400
TARGET_SCREEN_WIDTH := 1080
