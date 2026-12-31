FSTAB="$WORK_DIR/vendor/etc/fstab.exynos9820"
[ -f "$WORK_DIR/vendor/etc/fstab.exynos9825" ] && FSTAB="$WORK_DIR/vendor/etc/fstab.exynos9825"

LOG "- Disabling encryption"
LINE=$(sed -n "/^\/dev\/block\/by-name\/userdata/=" "$FSTAB")
sed -i "${LINE}s/,fileencryption=ice//g" "$FSTAB"

# ODE
sed -i -e "/ODE/d" -e "/keydata/d" -e "/keyrefuge/d" "$FSTAB"

LOG_STEP_IN "- Enabling updateable APEX images"
SET_PROP "vendor" "ro.apex.updatable" "true"
LOG_STEP_OUT

LOG_STEP_IN "- Enabling IncrementalFS"
SET_PROP "vendor" "ro.incremental.enable" "yes"
LOG_STEP_OUT

LOG_STEP_IN "- Enabling FS Verity"
SET_PROP "vendor" "ro.apk_verity.mode" "2"
LOG_STEP_OUT

LOG_STEP_IN "- Setting /data to F2FS"
FROM="noatime,nosuid,nodev,noauto_da_alloc,discard,journal_checksum,data=ordered,errors=panic"
TO="noatime,nosuid,nodev,discard,usrquota,grpquota,fsync_mode=nobarrier,reserve_root=32768,resgid=5678"
sed -i -e "${LINE}s/ext4/f2fs/g" -e "${LINE}s/$FROM/$TO/g" "$FSTAB"
if [[ "$FSTAB" == *"fstab.exynos9825" ]]; then
    # Note 10+ (exynos9825) uses GNSS 2.1 HAL instead of 2.0
    if [ -f "$WORK_DIR/vendor/etc/vintf/manifest.xml" ]; then
        sed -i 's/@2\.0::IGnss\/default/@2.1::IGnss\/default/g; s/@2\.0::ISehGnss\/default/@2.1::ISehGnss\/default/g' "$WORK_DIR/vendor/etc/vintf/manifest.xml"
        sed -i '/<name>android\.hardware\.gnss<\/name>/,/<\/hal>/ s/<version>2\.0<\/version>/<version>2.1<\/version>/' "$WORK_DIR/vendor/etc/vintf/manifest.xml"
        sed -i '/<name>vendor\.samsung\.hardware\.gnss<\/name>/,/<\/hal>/ s/<version>2\.0<\/version>/<version>2.1<\/version>/' "$WORK_DIR/vendor/etc/vintf/manifest.xml"
    fi
    sed -i 's|/dev/block/by-name/|/dev/block/platform/13d60000.ufs/by-name/|g' "$FSTAB"
    if [ -f "$WORK_DIR/vendor/etc/init/init.exynos9825.rc" ] && ! grep -q " /dev/block/by-name$" "$WORK_DIR/vendor/etc/init/init.exynos9825.rc"; then
        sed -i '/symlink \/dev\/block\/platform\/13d60000.ufs\/by-name\/persistent/a \    symlink /dev/block/platform/13d60000.ufs/by-name /dev/block/by-name' "$WORK_DIR/vendor/etc/init/init.exynos9825.rc"
    fi
fi
LOG_STEP_OUT

LOG_STEP_IN "- Disabling A2DP Offload"
SET_PROP "system" persist.bluetooth.a2dp_offload.disabled "true"
LOG_STEP_OUT

LOG_STEP_IN "- Setting SF flags"
SET_PROP "vendor" "debug.sf.latch_unsignaled" "1"
SET_PROP "vendor" "debug.sf.high_fps_late_app_phase_offset_ns" "0"
SET_PROP "vendor" "debug.sf.high_fps_late_sf_phase_offset_ns" "0"
LOG_STEP_OUT

LOG_STEP_IN "- Disabling HFR"
SET_PROP "vendor" "debug.sf.show_refresh_rate_overlay_render_rate" "true"
SET_PROP "vendor" "ro.surface_flinger.game_default_frame_rate_override" "60"
SET_PROP "vendor" "ro.surface_flinger.enable_frame_rate_override" "false"
SET_PROP "vendor" "ro.surface_flinger.use_content_detection_for_refresh_rate" "false"
LOG_STEP_OUT

LOG_STEP_IN "- Enabling Vulkan"
SET_PROP "vendor" "ro.hwui.use_vulkan" "true"
SET_PROP "vendor" "debug.hwui.use_hint_manager" "true"
LOG_STEP_OUT

# For some reason we are missing 2 permissions here: android.hardware.security.model.compatible and android.software.controls
# First one is related to encryption and second one to SmartThings Device Control
LOG "- Patching vendor permissions"
sed -i '$d' "$WORK_DIR/vendor/etc/permissions/handheld_core_hardware.xml"
{
    echo ""
    echo "    <!-- Indicate support for the Android security model per the CDD. -->"
    echo "    <feature name=\"android.hardware.security.model.compatible\"/>"
    echo ""
    echo "    <!--  Feature to specify if the device supports controls.  -->"
    echo "    <feature name=\"android.software.controls\"/>"
    echo "</permissions>"
} >> "$WORK_DIR/vendor/etc/permissions/handheld_core_hardware.xml"

LOG_STEP_IN "- Setting stock Bluetooth profiles" # from M625F 13
SET_PROP "product" "bluetooth.profile.asha.central.enabled" "true"
SET_PROP "product" "bluetooth.profile.a2dp.source.enabled" "true"
SET_PROP "product" "bluetooth.profile.avrcp.target.enabled" "true"
SET_PROP "product" "bluetooth.profile.bap.broadcast.assist.enabled" "false"
SET_PROP "product" "bluetooth.profile.bap.broadcast.source.enabled" "false"
SET_PROP "product" "bluetooth.profile.bap.unicast.client.enabled" "false"
SET_PROP "product" "bluetooth.profile.bas.client.enabled" "false"
SET_PROP "product" "bluetooth.profile.csip.set_coordinator.enabled" "false"
SET_PROP "product" "bluetooth.profile.gatt.enabled" "true"
SET_PROP "product" "bluetooth.profile.hap.client.enabled" "false"
SET_PROP "product" "bluetooth.profile.hfp.ag.enabled" "true"
SET_PROP "product" "bluetooth.profile.hid.device.enabled" "true"
SET_PROP "product" "bluetooth.profile.hid.host.enabled" "true"
SET_PROP "product" "bluetooth.profile.map.server.enabled" "true"
SET_PROP "product" "bluetooth.profile.mcp.server.enabled" "false"
SET_PROP "product" "bluetooth.profile.opp.enabled" "false"
SET_PROP "product" "bluetooth.profile.pan.nap.enabled" "true"
SET_PROP "product" "bluetooth.profile.pan.panu.enabled" "true"
SET_PROP "product" "bluetooth.profile.pbap.server.enabled" "true"
SET_PROP "product" "bluetooth.profile.sap.server.enabled" "true"
SET_PROP "product" "bluetooth.profile.ccp.server.enabled" "false"
SET_PROP "product" "bluetooth.profile.vcp.controller.enabled" "false"

# ADD_TO_WORK_DIR "b0sxxx" "system" "system/apex/com.android.bt.apex" 0 0 644 "u:object_r:system_file:s0"
LOG_STEP_OUT

# BT-lib-patch (disabled for One UI 8.5)
# if [ ! -f "$WORK_DIR/system/system/lib64/libbluetooth_jni.so" ]; then
#     LOG_STEP_IN "- Extracting libbluetooth_jni.so from com.android.bt.apex"

#     [ -d "$TMP_DIR" ] && EVAL "rm -rf \"$TMP_DIR\""
#     mkdir -p "$TMP_DIR"

#     EVAL "unzip -j \"$WORK_DIR/system/system/apex/com.android.bt.apex\" \"apex_payload.img\" -d \"$TMP_DIR\""

#     if ! sudo -n -v &> /dev/null; then
#         LOG "\033[0;33m! Asking user for sudo password\033[0m"
#         if ! sudo -v 2> /dev/null; then
#             ABORT "Root permissions are required to unpack APEX image"
#         fi
#     fi

#     mkdir -p "$TMP_DIR/tmp_out"
#     EVAL "sudo mount -o ro \"$TMP_DIR/apex_payload.img\" \"$TMP_DIR/tmp_out\""
#     EVAL "sudo cat \"$TMP_DIR/tmp_out/lib64/libbluetooth_jni.so\" > \"$WORK_DIR/system/system/lib64/libbluetooth_jni.so\""

#     EVAL "sudo umount \"$TMP_DIR/tmp_out\""
#     rm -rf "$TMP_DIR"

#     SET_METADATA "system" "system/lib64/libbluetooth_jni.so" 0 0 644 "u:object_r:system_lib_file:s0"

#     LOG_STEP_OUT
# fi

# # https://github.com/duhansysl/Bluetooth-Library-Patcher/blob/67e598ad142ed296b487a7a4585927c993d4f35d/hexpatcher.sh#L43
# HEX_PATCH "$WORK_DIR/system/system/lib64/libbluetooth_jni.so" \
#     "289765394805003736008052" "289765392a00001436008052"


# Devices without a /metadata partition need a writable tmpfs for aconfigd
if [ -f "$WORK_DIR/system/system/etc/init/aconfigd.rc" ] && ! grep -q "mount tmpfs tmpfs /metadata" "$WORK_DIR/system/system/etc/init/aconfigd.rc"; then
    sed -i '/^on early-init$/a\    mount tmpfs tmpfs /metadata nodev noexec nosuid mode=0755,uid=0,gid=1000\n    restorecon /metadata' "$WORK_DIR/system/system/etc/init/aconfigd.rc"
fi

# Android 16 bionic/scudo requires mremap in media seccomp policies
sed -i 's/^mremap: arg3 == 3$/mremap: 1/' "$WORK_DIR/vendor/etc/seccomp_policy/samsung.software.media.c2-base-policy"
grep -q "^mremap:" "$WORK_DIR/vendor/etc/seccomp_policy/mediacodec.policy" || printf "\nmremap: 1\n" >> "$WORK_DIR/vendor/etc/seccomp_policy/mediacodec.policy"

# Face Recognition 3.0 HAL (p3sxxx) + stock libFaceService/libsecfr
ADD_TO_WORK_DIR "p3sxxx" "vendor" "bin/hw/vendor.samsung.hardware.biometrics.face@3.0-service" 0 0 755 "u:object_r:hal_face_default_exec:s0"
ADD_TO_WORK_DIR "p3sxxx" "vendor" "etc/init/vendor.samsung.hardware.biometrics.face@3.0-service.rc" 0 0 644 "u:object_r:vendor_configs_file:s0"
ADD_TO_WORK_DIR "p3sxxx" "vendor" "lib64/vendor.samsung.hardware.biometrics.face@2.0.so" 0 0 644 "u:object_r:vendor_file:s0"
ADD_TO_WORK_DIR "p3sxxx" "vendor" "lib64/vendor.samsung.hardware.biometrics.face@3.0.so" 0 0 644 "u:object_r:vendor_file:s0"
ADD_TO_WORK_DIR "$TARGET_FIRMWARE" "system" "system/lib64/libFaceService.so" 0 0 644 "u:object_r:system_lib_file:s0"
ADD_TO_WORK_DIR "$TARGET_FIRMWARE" "system" "system/lib64/libsecfr_engine.so" 0 0 644 "u:object_r:system_lib_file:s0"
ADD_TO_WORK_DIR "$TARGET_FIRMWARE" "system" "system/lib64/libsecfr_model.so" 0 0 644 "u:object_r:system_lib_file:s0"

ADD_TO_WORK_DIR "$TARGET_FIRMWARE" "system" "system/lib64/android.hardware.biometrics.face@1.0.so" 0 0 644 "u:object_r:system_lib_file:s0"
cp -f "$WORK_DIR/system/system/lib64/android.hardware.biometrics.face@1.0.so" "$WORK_DIR/vendor/lib64/android.hardware.biometrics.face@1.0.so"
SET_METADATA "vendor" "lib64/android.hardware.biometrics.face@1.0.so" 0 0 644 "u:object_r:vendor_file:s0"

# Exynos 9820/9825 uses Keymaster 4.0 (no IRemotelyProvisionedComponent / RKPD).
# Disable RKP-only mode from One UI 8.5 product/etc/build.prop so keystore2
# falls back to Keymaster 4.0 attestation instead of failing with HARDWARE_TYPE_UNAVAILABLE.
SET_PROP "product" "remote_provisioning.tee.rkp_only" "0"

# Spoof device identity to Galaxy S24 Ultra (SM-S928B / e3q / e3qxxx)
SET_PROP "system" "ro.product.model" "SM-S928B"
SET_PROP "system" "ro.product.system.model" "SM-S928B"
SET_PROP "system" "ro.product.vendor.model" "SM-S928B"
SET_PROP "system" "ro.product.device" "e3q"
SET_PROP "system" "ro.product.name" "e3qxxx"
SET_PROP "system" "ro.product.device_for_attestation" "e3q"
SET_PROP "system" "ro.product.name_for_attestation" "e3qxxx"
SET_PROP "system" "ro.product.model_for_attestation" "SM-S928B"
SET_PROP "system" "ro.build.fingerprint" "samsung/e3qxxx/e3q:16/BP4A.251205.006/S928BXXS4CYK9:user/release-keys"
SET_PROP "system" "persist.sys.iss.flag_altermodel" "1"
SET_PROP "system" "persist.sys.iss.altermodel" "SM-S928B"
SET_PROP "product" "ro.product.product.model" "SM-S928B"
SET_PROP "product" "ro.product.product.name" "e3qxxx"
SET_PROP "product" "ro.product.product.device" "e3q"
SET_PROP "system_ext" "ro.product.system_ext.model" "SM-S928B"
SET_PROP "system_ext" "ro.product.system_ext.name" "e3qxxx"
SET_PROP "system_ext" "ro.product.system_ext.device" "e3q"
SET_PROP "odm" "ro.product.odm.model" "SM-S928B"
SET_PROP "odm" "ro.product.odm.name" "e3qxxx"
SET_PROP "odm" "ro.product.odm.device" "e3q"

# Fix Samsung One UI 8.5 ACodec::reconfigEncoder4OtherApps FORTIFY crash (fread 512 into 255-byte buffer)
HEX_PATCH "$WORK_DIR/system/system/lib64/libstagefright.so" \
    "e04300912100805202408052e30314aae41f8052" "e043009121008052c21f8052e30314aae41f8052"
# Fix com_android_bt APEX namespace lookup for libvkmanager.so / vaultkeeper / libhidlbase
PATCHELF="$SRC_DIR/out/tools/bin/patchelf"
[ ! -x "$PATCHELF" ] && PATCHELF="$(command -v patchelf 2>/dev/null || true)"
if [ -n "$PATCHELF" ]; then
    for lib in libvkmanager.so vendor.samsung.hardware.security.vaultkeeper@2.0.so libhidlbase.so; do
        if [ -f "$WORK_DIR/system/system/lib64/$lib" ]; then
            "$PATCHELF" --set-rpath /system/lib64 "$WORK_DIR/system/system/lib64/$lib"
        fi
    done
fi

# Android 17 libui.so blocks Gralloc2/3Mapper when android_get_device_api_level() > 35;
# NOP the three b.gt guards so Exynos 9820/9825 gralloc-mapper@2.0-impl-2.1 loads.
if [ -f "$WORK_DIR/system/system/lib64/libui.so" ]; then
    LOG "- Patching libui.so to allow Gralloc2Mapper on API 37"
    HEX_PATCH "$WORK_DIR/system/system/lib64/libui.so" "1f8c0071ac030054" "1f8c00711f2003d5" || true
    HEX_PATCH "$WORK_DIR/system/system/lib64/libui.so" "1f8c0071ac050054" "1f8c00711f2003d5" || true
    HEX_PATCH "$WORK_DIR/system/system/lib64/libui.so" "1f8c00716c000054" "1f8c00711f2003d5" || true
fi

# Android 17 graphics on Mali-G76: SurfaceFlinger uses skiaglthreaded (no shader priming), HWUI uses Vulkan
SET_PROP "system" "debug.renderengine.backend" "skiaglthreaded"
SET_PROP "system" "service.sf.prime_shader_cache" "0"
SET_PROP "system" "ro.hwui.use_vulkan" "true"

# Prefer hardware Exynos OMX encoders/decoders over mediaswcodec (avoids swcodec APEX libui Gralloc2Mapper abort)
SET_PROP "system" "debug.stagefright.omx_default_rank" "0"

# Persist Bluetooth VaultKeeper key in /data/misc/bluedroid/.bt_vk_key via libvkmanager.so shim
if [ -f "$WORK_DIR/system/system/lib64/libvkmanager.so" ] && [ -f "$SRC_DIR/platform/exynos9820/patches/miscs/bt_vk_shim/libvkmanager.so" ]; then
    LOG "- Installing Bluetooth VaultKeeper persistence shim (libvkmanager.so)"
    mv -f "$WORK_DIR/system/system/lib64/libvkmanager.so" "$WORK_DIR/system/system/lib64/libvkmanager_real.so"
    if [ -n "$PATCHELF" ]; then
        "$PATCHELF" --set-soname libvkmanager_real.so "$WORK_DIR/system/system/lib64/libvkmanager_real.so"
        "$PATCHELF" --set-rpath /system/lib64 "$WORK_DIR/system/system/lib64/libvkmanager_real.so"
    fi
    cp -f "$SRC_DIR/platform/exynos9820/patches/miscs/bt_vk_shim/libvkmanager.so" "$WORK_DIR/system/system/lib64/libvkmanager.so"
    SET_METADATA "system" "system/lib64/libvkmanager_real.so" 0 0 644 "u:object_r:system_lib_file:s0"
    SET_METADATA "system" "system/lib64/libvkmanager.so" 0 0 644 "u:object_r:system_lib_file:s0"
fi

# Patch mediaswcodec APEX libui.so Gralloc2Mapper API 37 guard via init bind-mount (fixes video recording)
if [ -f "$SRC_DIR/platform/exynos9820/patches/miscs/swcodec_fix/libui_swcodec.so" ]; then
    LOG "- Installing mediaswcodec APEX libui.so Gralloc2Mapper fix"
    cp -f "$SRC_DIR/platform/exynos9820/patches/miscs/swcodec_fix/libui_swcodec.so" "$WORK_DIR/system/system/lib64/libui_swcodec.so"
    SET_METADATA "system" "system/lib64/libui_swcodec.so" 0 0 644 "u:object_r:system_lib_file:s0"
    cp -f "$SRC_DIR/platform/exynos9820/patches/miscs/swcodec_fix/swcodec_libui_fix.rc" "$WORK_DIR/system/system/etc/init/swcodec_libui_fix.rc"
    SET_METADATA "system" "system/etc/init/swcodec_libui_fix.rc" 0 0 644 "u:object_r:system_file:s0"
fi
