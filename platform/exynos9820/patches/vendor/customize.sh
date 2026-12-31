LOG_STEP_IN "- Updating Vendor HALs"
BLOBS_LIST="
bin/hw/vendor.samsung.hardware.vibrator@2.2-service
bin/hw/vendor.samsung.hardware.sysinput@1.2-service
bin/hw/vendor.samsung.hardware.snap@1.2-service
etc/audio_policy_configuration_sec.xml
etc/init/vendor.samsung.hardware.sysinput@1.2-service.rc
etc/init/vendor.samsung.hardware.vibrator@2.2-service.rc
lib/hw/android.hardware.graphics.mapper@2.0-impl.so
lib/hw/vendor.samsung.hardware.snap@1.2-impl.so
lib/vendor.samsung.hardware.snap@1.0.so
lib/vendor.samsung.hardware.snap@1.1.so
lib/vendor.samsung.hardware.snap@1.2.so
lib64/vendor.samsung.hardware.snap@1.0.so
lib64/vendor.samsung.hardware.snap@1.1.so
lib64/vendor.samsung.hardware.snap@1.2.so
lib64/vendor.samsung.hardware.vibrator@2.0.so
lib64/vendor.samsung.hardware.vibrator@2.1.so
lib64/vendor.samsung.hardware.vibrator@2.2.so
lib64/hw/android.hardware.graphics.mapper@2.0-impl.so
lib64/hw/vendor.samsung.hardware.snap@1.2-impl.so
"
for blob in $BLOBS_LIST
do
    DELETE_FROM_WORK_DIR "vendor" "$blob"
done
LOG_STEP_OUT

LOG_STEP_IN "- Removing RenderScript"
BLOBS_LIST="
bin/bcc_mali
lib/libmalicore.bc
lib/libclcore.bc
lib/libclcore_neon.bc
lib/libRSDriverArm.so
lib64/libLLVM_android_mali.so
lib64/libbcc_mali.so
lib64/libbccArm.so
lib64/libclcore.bc
lib64/libmalicore.bc
lib64/libRSDriverArm.so
"
for blob in $BLOBS_LIST
do
    DELETE_FROM_WORK_DIR "vendor" "$blob"
done
LOG_STEP_OUT

LOG "- Fixing SNAP AIDL SELinux rule"
sed -i "s/(allow snap_hidl hal_snap_service (service_manager (find)))/(allow snap_hidl hal_snap_service (service_manager (add find)))/g" "$WORK_DIR/vendor/etc/selinux/vendor_sepolicy.cil"

LOG "- Fixing JSQZ node permission"
echo "/dev/jsqz                 0660   mediacodec     camera" >> $WORK_DIR/vendor/ueventd.rc

LOG_STEP_IN "- Adding S21 (p3sxxx) Light HAL"
ADD_TO_WORK_DIR "p3sxxx" "vendor" "bin/hw/vendor.samsung.hardware.light-service"
ADD_TO_WORK_DIR "p3sxxx" "vendor" "lib64/android.hardware.light-V1-ndk_platform.so"
ADD_TO_WORK_DIR "p3sxxx" "vendor" "lib64/vendor.samsung.hardware.light-V1-ndk_platform.so"
LOG_STEP_OUT

if [ -f "$WORK_DIR/vendor/etc/init/teegris_v3.rc" ]; then
    sed -i 's/^[[:space:]]*wait_for_prop vendor\.tz/    # wait_for_prop vendor.tz/g' "$WORK_DIR/vendor/etc/init/teegris_v3.rc"
fi

LOG "- Updating libteecl.so and ueventd.rc for /dev/tziwshmem"
if [ -f "$WORK_DIR/vendor/ueventd.rc" ] && ! grep -q "/dev/tziwshmem" "$WORK_DIR/vendor/ueventd.rc"; then
    sed -i '/\/dev\/tziwsock/a /dev/tziwshmem              0666   system     system' "$WORK_DIR/vendor/ueventd.rc"
fi

# Replace stock Android 12 exynos9825 HWC/gralloc with matching exynos9820 blobs
if [ -f "$WORK_DIR/vendor/lib64/hw/hwcomposer.exynos9820.so" ]; then
    for lib in hwcomposer gralloc; do
        cp -f "$WORK_DIR/vendor/lib/hw/${lib}.exynos9820.so" "$WORK_DIR/vendor/lib/hw/${lib}.exynos9825.so"
        cp -f "$WORK_DIR/vendor/lib64/hw/${lib}.exynos9820.so" "$WORK_DIR/vendor/lib64/hw/${lib}.exynos9825.so"
    done
fi

# Android 17 ueventd reads /vendor/etc/ueventd.rc (legacy /vendor/ueventd.rc is ignored)
if [ -f "$WORK_DIR/vendor/ueventd.rc" ]; then
    cp -f "$WORK_DIR/vendor/ueventd.rc" "$WORK_DIR/vendor/etc/ueventd.rc"
    SET_METADATA "vendor" "etc/ueventd.rc" 0 0 644 "u:object_r:vendor_configs_file:s0"
fi

# Android 17 removed /dev/ion from plat_file_contexts; label it as ion_device in vendor_file_contexts
if [ -f "$WORK_DIR/vendor/etc/selinux/vendor_file_contexts" ] && ! grep -q '^/dev/ion ' "$WORK_DIR/vendor/etc/selinux/vendor_file_contexts"; then
    echo '/dev/ion                u:object_r:ion_device:s0' >> "$WORK_DIR/vendor/etc/selinux/vendor_file_contexts"
fi

# Eternal One 9.0: TEEGRIS 3.1 FaceBridge + face_cam_helper (Stage 3)
if [ -f "$SRC_DIR/platform/exynos9820/face_bridge/libFaceService.so" ]; then
    LOG_STEP_IN "- Installing TEEGRIS 3.1 FaceBridge & face_cam_helper"
    cp -f "$SRC_DIR/platform/exynos9820/face_bridge/libFaceService.so" "$WORK_DIR/vendor/lib64/libFaceService.so"
    SET_METADATA "vendor" "lib64/libFaceService.so" 0 0 644 "u:object_r:same_process_hal_file:s0"
    if [ -f "$SRC_DIR/platform/exynos9820/face_bridge/face_cam_helper" ]; then
        cp -f "$SRC_DIR/platform/exynos9820/face_bridge/face_cam_helper" "$WORK_DIR/system/system/bin/face_cam_helper"
        SET_METADATA "system" "system/bin/face_cam_helper" 0 2000 755 "u:object_r:system_file:s0"
    fi
    if [ -f "$SRC_DIR/platform/exynos9820/face_bridge/face_cam_helper.rc" ]; then
        cp -f "$SRC_DIR/platform/exynos9820/face_bridge/face_cam_helper.rc" "$WORK_DIR/system/system/etc/init/face_cam_helper.rc"
        SET_METADATA "system" "system/etc/init/face_cam_helper.rc" 0 0 644 "u:object_r:system_file:s0"
    fi
    LOG_STEP_OUT
fi
