## Device / Change Summary

<!-- Briefly describe your PR (e.g., "Add initial Eternal One 9.0 support for <device>" or "Fix <issue> on <codename>"). -->

- **Device Name:** <!-- e.g. Samsung Galaxy S10+ -->
- **Model Number(s):** <!-- e.g. SM-G975F -->
- **Codename:** <!-- e.g. beyond2lte -->
- **SoC:** <!-- e.g. Exynos 9820 / Exynos 9825 / Snapdragon 855 -->
- **Target Branch:** `seventeen` (Eternal One 9.0 / One UI 9.0 / Android 17)

---

## Port Structure Checklist

Make sure your device port follows the repository layout:

- [ ] `target/<codename>/config.sh` configured (firmware, partition sizes, `TARGET_SINGLE_SYSTEM_IMAGE`, flags)
- [ ] `target/<codename>/sff.sh` (Samsung Floating Features) configured for the device
- [ ] `target/<codename>/postinstall.edify` configured
- [ ] `target/<codename>/overlay/` and `target/<codename>/patches/` added (only device-specific changes)
- [ ] Kernel source / prebuilt reference documented (branch, repo URL, KernelSU/SuSFS status)
- [ ] No unrelated changes to other devices (`target/d2s/`, etc.) or to `sixteen` branch

---

## Hardware Test Status

Mark what has been tested on real hardware:

| Feature | Status (`Working` / `WIP` / `Broken` / `N/A`) | Notes |
| --- | --- | --- |
| Boot to System | | |
| Display & Brightness | | |
| Touchscreen / DT2W | | |
| Fingerprint / Biometrics | | |
| Wi-Fi & Hotspot | | |
| Bluetooth | | |
| RIL / Calls / Mobile Data | | |
| Audio (Speakers / Mic / BT) | | |
| Camera (Rear / Front / Video) | | |
| Sensors & GPS | | |
| Vibration / Haptics | | |
| USB / MTP / ADB / Fast Charging | | |
| S-Pen / NFC / DeX (if applicable) | | |

---

## Kernel & Build Information

- **Kernel Repo & Branch:** <!-- link to your kernel source -->
- **Kernel Version:** <!-- e.g. 4.14.x / 5.10.x GKI -->
- **Tested Recovery:** <!-- e.g. OrangeFox / TWRP version -->
- **Clean Flash Tested:** [ ] Yes / [ ] No

---

## Known Issues & Additional Notes

<!-- List any remaining bugs, logs, or special flashing instructions. -->
