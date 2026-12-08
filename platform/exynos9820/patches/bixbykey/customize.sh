if [[ "$TARGET_CODENAME" != "d2s" ]]; then
    LOG "- Setting key code 703 to VOICE_ASSIST"
    sed -i "s/WINK/VOICE_ASSIST/g" "$WORK_DIR/system/system/usr/keylayout/Generic_internal.kl"
else
    LOG "- $TARGET_CODENAME detected. Skipping."
fi
