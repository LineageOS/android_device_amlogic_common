#
# SPDX-FileCopyrightText: The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#

## AAPT
ifeq ($(PRODUCT_IS_ATV),true)
PRODUCT_AAPT_PREF_CONFIG := xhdpi
else
PRODUCT_AAPT_PREF_CONFIG := hdpi
endif

## Architecture
TARGET_SUPPORTS_32_BIT_APPS := true

## Audio
PRODUCT_COPY_FILES += \
    frameworks/av/services/audiopolicy/config/audio_policy_volumes.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_volumes.xml \
    frameworks/av/services/audiopolicy/config/default_volume_tables.xml:$(TARGET_COPY_OUT_VENDOR)/etc/default_volume_tables.xml \
    frameworks/av/services/audiopolicy/config/r_submix_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/r_submix_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/surround_sound_configuration_5_0.xml:$(TARGET_COPY_OUT_VENDOR)/etc/surround_sound_configuration_5_0.xml \
    frameworks/av/services/audiopolicy/config/usb_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/usb_audio_policy_configuration.xml

PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.audio.output.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.audio.output.xml

PRODUCT_PACKAGES += \
    audio.r_submix.default \
    audio.usb.default

ifeq ($(PRODUCT_IS_ATV),true)
PRODUCT_PACKAGES += \
    AmlogicAudioOutput
endif

## Bluetooth
ifeq ($(BOARD_HAVE_BLUETOOTH),false)
PRODUCT_PROPERTY_OVERRIDES += \
    config.disable_bluetooth=true
else
PRODUCT_PACKAGES += \
    audio.bluetooth.default \
    android.hardware.bluetooth.audio-impl \
    android.hardware.bluetooth@1.1-service.amlogic

PRODUCT_PROPERTY_OVERRIDES += \
    ro.vendor.autoconnectbt.btclass=50c \
    ro.vendor.autoconnectbt.isneed=false \
    ro.vendor.autoconnectbt.macprefix=00:CD:FF \
    ro.vendor.autoconnectbt.nameprefix=Amlogic_RC \
    ro.vendor.autoconnectbt.rssilimit=70

PRODUCT_COPY_FILES +=  \
    frameworks/native/data/etc/android.hardware.bluetooth.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth.xml \
    frameworks/native/data/etc/android.hardware.bluetooth_le.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth_le.xml
endif

## Boot animation
ifeq ($(PRODUCT_IS_ATV),true)
TARGET_SCREEN_HEIGHT := 1080
TARGET_SCREEN_WIDTH := 1920
endif

## Characteristics
ifeq ($(PRODUCT_IS_ATV),true)
PRODUCT_CHARACTERISTICS := tv
else ifneq ($(PRODUCT_IS_AUTOMOTIVE),true)
PRODUCT_CHARACTERISTICS := tablet
endif

## DRM
PRODUCT_PACKAGES += \
    android.hardware.drm-service.clearkey

ifneq ($(TARGET_HAS_TEE),false)
PRODUCT_VENDOR_LINKER_CONFIG_FRAGMENTS += \
    $(LOCAL_PATH)/configs/drm/linker.config.json
endif

## Dumpstate
PRODUCT_PACKAGES += \
    android.hardware.dumpstate-service.amlogic

## Fastboot
PRODUCT_PACKAGES += \
    android.hardware.fastboot-service.amlogic_recovery

## Gatekeeper
ifneq ($(filter false,$(TARGET_HAS_TEE) $(TARGET_SHIPS_GATEKEEPER_TA)),)
PRODUCT_PACKAGES += \
    com.android.hardware.gatekeeper.nonsecure
else
PRODUCT_PACKAGES += \
    android.hardware.gatekeeper-service.amlogic
endif

## Health
PRODUCT_PACKAGES += \
    android.hardware.health-service.batteryless

## HDMI CEC
ifeq ($(PRODUCT_IS_ATV),true)
PRODUCT_PACKAGES += \
    android.hardware.tv.hdmi.cec-service.amlogic \
    android.hardware.tv.hdmi.connection-service.amlogic

PRODUCT_COPY_FILES +=  \
    frameworks/native/data/etc/android.hardware.hdmi.cec.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.hdmi.cec.xml
endif

## Init
PRODUCT_PACKAGES += \
    ueventd.amlogic.rc

# ION
$(call soong_config_set_bool,libion,legacy_impl,true)

# IR
ifeq ($(PRODUCT_IS_ATV),true)
PRODUCT_PACKAGES += \
    AmlogicRemoteButtons \
    TvSettingsOverlayAmlogic
endif

## Keymaster
ifeq ($(TARGET_HAS_TEE),false)
PRODUCT_PACKAGES += \
    android.hardware.keymaster@4.1-service
endif

## Logo
ifneq ($(PRODUCT_IS_ATV),true)
LOGO_FILES := $(LOCAL_PATH)/logo/mobile
else
LOGO_FILES := $(LOCAL_PATH)/logo/tv
endif

PRODUCT_HOST_PACKAGES += \
    res_packer

## Memtrack
PRODUCT_PACKAGES += \
    android.hardware.memtrack-service.amlogic

## OEM Lock
ifneq ($(TARGET_HAS_TEE),false)
PRODUCT_PACKAGES += \
    android.hardware.oemlock-service.amlogic

PRODUCT_DEFAULT_PROPERTY_OVERRIDES += \
    ro.oem_unlock_supported=1
endif

## Overlays
PRODUCT_PACKAGES += \
    FrameworksOverlayAmlogic \
    LineageSDKOverlayAmlogic

ifneq ($(PRODUCT_IS_ATV),true)
PRODUCT_PACKAGES += \
    FrameworksOverlayAmlogicTablet \
    LineageSDKOverlayAmlogicTablet \
    SettingsOverlayAmlogicTablet \
    SettingsProviderOverlayAmlogicTablet \
    SystemUIOverlayAmlogicTablet
endif

PRODUCT_ENFORCE_RRO_TARGETS := *

## Permissions (Hardware)
PRODUCT_COPY_FILES +=  \
    frameworks/native/data/etc/android.hardware.ethernet.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.ethernet.xml \
    frameworks/native/data/etc/android.hardware.location.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.location.xml \
    frameworks/native/data/etc/android.hardware.screen.landscape.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.screen.landscape.xml

ifneq ($(PRODUCT_IS_ATV),true)
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.screen.portrait.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.screen.portrait.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.touchscreen.multitouch.xml
endif

## Permissions (Software)
PRODUCT_COPY_FILES +=  \
    frameworks/native/data/etc/android.software.app_widgets.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.app_widgets.xml \
    frameworks/native/data/etc/android.software.backup.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.backup.xml \
    frameworks/native/data/etc/android.software.cts.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.cts.xml \
    frameworks/native/data/etc/android.software.ipsec_tunnels.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.ipsec_tunnels.xml \
    frameworks/native/data/etc/android.software.picture_in_picture.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.picture_in_picture.xml \
    frameworks/native/data/etc/android.software.verified_boot.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.verified_boot.xml \
    frameworks/native/data/etc/android.software.voice_recognizers.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.voice_recognizers.xml

ifneq ($(PRODUCT_IS_ATV),true)
PRODUCT_COPY_FILES +=  \
    frameworks/native/data/etc/android.software.secure_lock_screen.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.secure_lock_screen.xml
endif

## Soong namespaces
PRODUCT_SOONG_NAMESPACES += \
    $(LOCAL_PATH) \
    hardware/amlogic

ifeq ($(PRODUCT_IS_ATV),true)
PRODUCT_SOONG_NAMESPACES += \
    $(LOCAL_PATH)/packages
endif

## Thermal
PRODUCT_PACKAGES += \
    android.hardware.thermal-service.amlogic

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/thermal/thermal_info_config.json:$(TARGET_COPY_OUT_VENDOR)/etc/thermal_info_config.json

## USB
PRODUCT_PACKAGES += \
    android.hardware.usb-service.amlogic \
    android.hardware.usb.gadget-service.amlogic

PRODUCT_COPY_FILES +=  \
    frameworks/native/data/etc/android.hardware.usb.accessory.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.usb.accessory.xml \
    frameworks/native/data/etc/android.hardware.usb.host.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.usb.host.xml

## VINTF
DEVICE_FRAMEWORK_COMPATIBILITY_MATRIX_FILE := $(LOCAL_PATH)/vendor_framework_compatibility_matrix.xml
DEVICE_MATRIX_FILE := $(LOCAL_PATH)/compatibility_matrix.xml

## Wi-Fi
ifneq ($(BOARD_HAVE_WIFI),false)
PRODUCT_PACKAGES += \
    hostapd \
    libwpa_client \
    WifiOverlay \
    wpa_supplicant \
    wpa_supplicant.conf

ifneq ($(TARGET_HAVE_WIFIHAL),false)
PRODUCT_PACKAGES += \
    android.hardware.wifi-service
endif

PRODUCT_COPY_FILES +=  \
    $(LOCAL_PATH)/configs/wifi/p2p_supplicant_overlay.conf:$(TARGET_COPY_OUT_VENDOR)/etc/wifi/p2p_supplicant_overlay.conf \
    $(LOCAL_PATH)/configs/wifi/wpa_supplicant_overlay.conf:$(TARGET_COPY_OUT_VENDOR)/etc/wifi/wpa_supplicant_overlay.conf

PRODUCT_COPY_FILES += \
    external/wireless-regdb/regulatory.db:$(TARGET_COPY_OUT_VENDOR)/lib/firmware/regulatory.db \
    external/wireless-regdb/regulatory.db.p7s:$(TARGET_COPY_OUT_VENDOR)/lib/firmware/regulatory.db.p7s

PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/android.hardware.wifi.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.xml \
    frameworks/native/data/etc/android.hardware.wifi.direct.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.direct.xml \
    frameworks/native/data/etc/android.hardware.wifi.passpoint.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.passpoint.xml
endif
