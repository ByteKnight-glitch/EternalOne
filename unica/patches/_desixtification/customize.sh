if [[ $TARGET_SINGLE_SYSTEM_IMAGE == "qssi" || $TARGET_SINGLE_SYSTEM_IMAGE == "essi" ]]; then
    LOG_STEP_IN "- Target device with 32-Bit HALs detected."

    LOG_STEP_IN "- Adding S23 FE (r11sxxx) lib/ blobs"
    ADD_TO_WORK_DIR "r11sxxx" "system" "system/lib" 0 0 644

    BLOBS_LIST="
    system/bin/bootstrap/linker
    system/bin/bootstrap/linker_asan
    "
    for blob in $BLOBS_LIST
    do
        ADD_TO_WORK_DIR "r11sxxx" "system" "$blob"
    done
    LOG_STEP_OUT

    # Keep stock Android 17 com.android.runtime.apex (64-bit linkerconfig/linker64) and extract
    # only the 32-bit linker + bionic libs from r11sxxx com.android.runtime.apex into /system
    if [ -f "$SRC_DIR/prebuilts/samsung/r11sxxx/system/apex/com.android.runtime.apex" ]; then
        LOG_STEP_IN "- Extracting 32-bit runtime linker and bionic libs from r11sxxx"
        mkdir -p "$TMP_DIR/runtime_32"
        EVAL "unzip -o -q -j \"$SRC_DIR/prebuilts/samsung/r11sxxx/system/apex/com.android.runtime.apex\" apex_payload.img -d \"$TMP_DIR/runtime_32\""

        rm -f "$WORK_DIR/system/system/bin/linker" "$WORK_DIR/system/system/bin/linker_asan"
        EVAL "debugfs -R \"dump bin/linker $WORK_DIR/system/system/bin/linker\" \"$TMP_DIR/runtime_32/apex_payload.img\""
        chmod 755 "$WORK_DIR/system/system/bin/linker"
        ln -sf "/system/bin/linker" "$WORK_DIR/system/system/bin/linker_asan"
        SET_METADATA "system" "system/bin/linker" 0 0 755 "u:object_r:system_linker_exec:s0"
        SET_METADATA "system" "system/bin/linker_asan" 0 0 755 "u:object_r:system_file:s0"

        for lib in libc.so libdl.so libdl_android.so libm.so; do
            rm -f "$WORK_DIR/system/system/lib/$lib"
            EVAL "debugfs -R \"dump lib/bionic/$lib $WORK_DIR/system/system/lib/$lib\" \"$TMP_DIR/runtime_32/apex_payload.img\""
            chmod 644 "$WORK_DIR/system/system/lib/$lib"
            SET_METADATA "system" "system/lib/$lib" 0 0 644 "u:object_r:system_lib_file:s0"
        done
        rm -rf "$TMP_DIR/runtime_32"
        LOG_STEP_OUT
    fi

    LOG_STEP_IN "- Setting props"
    SET_PROP "vendor" "ro.vendor.product.cpu.abilist" "arm64-v8a"
    SET_PROP "vendor" "ro.vendor.product.cpu.abilist32" ""
    SET_PROP "vendor" "ro.vendor.product.cpu.abilist64" "arm64-v8a"
    SET_PROP "vendor" "ro.zygote" "zygote64"
    SET_PROP "vendor" "dalvik.vm.dex2oat64.enabled" "true"
    LOG_STEP_OUT

    LOG_STEP_OUT
else
    LOG "- Target device does not use 32-Bit HALs. Ignoring."
fi

    # Extract 32-bit ICU libraries from r11sxxx com.android.i18n.apex for 32-bit HALs (e.g. vendor.media.omx)
    if [ -f "$SRC_DIR/prebuilts/samsung/r11sxxx/system/apex/com.android.i18n.apex" ]; then
        mkdir -p "$TMP_DIR/i18n_32"
        EVAL "unzip -o -q -j \"$SRC_DIR/prebuilts/samsung/r11sxxx/system/apex/com.android.i18n.apex\" apex_payload.img -d \"$TMP_DIR/i18n_32\""
        for lib in libandroidicu.so libicu.so libicu_jni.so libicui18n.so libicuuc.so; do
            EVAL "debugfs -R \"dump lib/$lib $WORK_DIR/system/system/lib/$lib\" \"$TMP_DIR/i18n_32/apex_payload.img\""
            cp -f "$WORK_DIR/system/system/lib/$lib" "$WORK_DIR/vendor/lib/$lib"
            SET_METADATA "system" "system/lib/$lib" 0 0 644 "u:object_r:system_lib_file:s0"
            SET_METADATA "vendor" "lib/$lib" 0 0 644 "u:object_r:vendor_file:s0"
        done
        rm -rf "$TMP_DIR/i18n_32"
    fi
