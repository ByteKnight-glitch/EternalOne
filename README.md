<h1 align="center">Eternal One 9.0</h1>

<p align="center">
  <a href="https://github.com/ByteKnight-glitch/EternalOne/blob/seventeen/LICENSE"><img loading="lazy" src="https://img.shields.io/github/license/ByteKnight-glitch/EternalOne?style=for-the-badge&logo=github"/></a>
  <a href="https://github.com/ByteKnight-glitch/EternalOne/commits/seventeen"><img loading="lazy" src="https://img.shields.io/github/last-commit/ByteKnight-glitch/EternalOne/seventeen?style=for-the-badge"/></a>
  <img loading="lazy" src="https://img.shields.io/badge/One%20UI%209.0-Android%2017%20(SDK%2037)-2979FF?style=for-the-badge&logo=android&logoColor=white"/>
</p>

<p align="center"><strong>Eternal One 9.0</strong> is a custom <strong>One UI 9.0 (Android 17 / SDK 37)</strong> port for the <strong>Samsung Galaxy Note 10+ Exynos (<code>SM-N975F</code> / <code>d2s</code>)</strong>, built on the UN1CA / ExtremeROM build system.</p>

---

## Overview
- **OS / Base:** One UI 9.0 (Android 17, SDK 37) ported from **Galaxy S25 FE (`SM-S731B/EUX`, `S731BXXSBCZK3`)**
- **Target Device:** Samsung Galaxy Note 10+ Exynos (`SM-N975F` / `d2s`, Exynos 9825)
- **Kernels ([EternalOne-Kernel-exynos9820](https://github.com/ByteKnight-glitch/EternalOne-Kernel-exynos9820)):**
  - **Production (`oneui9`):** Linux `4.14.356` with Android 17 BPF backports & `sidex15/KernelSU-Next` (`legacy-susfs-v2`)
  - **GKI 2.0 Forward-Port (`5.10-gki-research`, [`r118`](https://github.com/ByteKnight-glitch/EternalOne-Kernel-exynos9820/releases/tag/v5.10.276-d2s-r118)):** Live-booting Linux `5.10.276` GKI 2.0 with Display, GPU, Full Audio & Clean Mic Capture (`CS47L92`/`ABOX Calliope2`), Camera (`fimc-is2`/SMFC/GDC/OIS), MFC 1080p/4K HW Video Enc/Dec & Gallery Playback, Wired & Wireless Charging, Sensors (`SSP/BBD`), Vibration (`CS40L2X`), Wi-Fi 6, Modem, `ksmbd` Storage Share, `KernelSU-Next` `dev` (`33809`) + `SuSFS v2.4.0` (AVC Log Spoofing) + ThinLTO
- **Active Branch:** `seventeen` (One UI 9.0 / Android 17). The previous One UI 8.5 base is preserved untouched on `sixteen`.

## Highlights & Fixes
- **Full One UI 9.0 (Android 17) Bringup:** Fixed `/dev/ion` SELinux labeling (`ion_device`), patched `libui.so` Gralloc2Mapper API 37 guards for Exynos 9825 HWC display rendering, configured `skiaglthreaded` / Vulkan HWUI graphics props, and set `433 dp` default minimum width (`399/532 dpi`).
- **One UI 9.0 Samsung Camera (`SM-S731B`):** Full native One UI 9.0 Camera app adapted for Note 10+ (`0.5x` Ultra-Wide, `1x` Wide, `2x`/`4x`/`10x` Zoom, Portrait, Night Mode, and Single Take) via updated `camera-feature.xml` and One UI 9.0 `VENDOR_LIB_INFO` nodes (`llhdr.arcsoft.v4`, `mfhdr.arcsoft.v4`, `image_codec.samsung.v2`, `hifills.mpi.v1`, `ai_clear_zoom.arcsoft.v2`, `scene_detection.samsung.v1`).
- **Face Recognition (`FaceBridge` Stage 3 + `face_cam_helper`):** Custom TEEGRIS 3.1 `libFaceService.so` HIDL 3.0 bridge paired with `face_cam_helper` (Camera2 NDK front-camera NV21 streamer over `@face_cam_helper`).
- **Hardware Video Encoding Priority:** Enabled `debug.stagefright.omx_default_rank=0` to prioritize Exynos MFC hardware OMX encoders over software Codec2.
- **Custom OLED Bootlogo (`up_param`):** Samsung Galaxy Note 10+ `with Galaxy AI` OLED splash (`1440p` & `1080p`) while preserving the stock Download Mode (`warning.jpg`) screen.
- **Bluetooth Pairing Persistence (`BT_VK_SHIM`):** Custom lightweight `libvkmanager.so` shim persisting Bluetooth VaultKeeper keys across reboots without breaking `com.android.bt.apex`.
- **GitHub Actions CI (`build_eternal_one.yml`):** Dedicated `workflow_dispatch` workflow for `d2s` using `samloader-rs v3.0.0`, a `ble_spen` toggle (**OFF by default** to disable BLE S-Pen / Air Actions while keeping passive Wacom S-Pen active), automatic GitHub pre-release publishing (`softprops/action-gh-release@v2` with auto-split >1900 MB), optional Google Drive upload (`rclone` via `RCLONE_CONFIG`), and optional GoFile upload.
- **Stability & DeKnox:** Rebased KnoxGuard removal (`0002-Nuke-KnoxGuardService.patch`), fixed `com.sec.android.sdhms` `SiopExpression` NPE & suppressed SSRM warning dialog, and restored stock `libengmode_server.so` to eliminate `SCREEN_OFF` system ANRs.

## Known Issues
- **Face Recognition (TEEGRIS Blowfish TA):** `FaceBridge` (`libFaceService.so`), `libsecfr_engine.so`, `tzdaemon`, and `face_cam_helper` connect cleanly and match the stock N975F ABI (`sec_fr_frame_info_t`, 69-byte `HAT`, `g_rotation = 270`, `pixel_format = 0`), but the proprietary Blowfish TA (`00000000-0000-0000-0000-5345435f4652`) currently exits early in `~1.5 ms` returning `ret=1, prog=0, state=0` with no error string. Ultrasonic Fingerprint (`QBT2000`) works normally.

## Contributing / Porting to Other Devices
Community device ports are welcome. To add support for a new phone model:

1. Fork the repository and create a branch from `seventeen`.
2. Choose the phone's exact Samsung codename, model number, and regional variant. Use a separate target directory for each codename, such as `d1`, `d1xks`, `d2s`, or `d2xks`, and for the Galaxy S10 family, `beyond1lte`, `beyond0lte`, or `beyond2lte` for S10, S10e, and S10+ respectively.
3. Find the closest supported device that shares the same motherboard, SoC, partition layout, and hardware. Copy that target as a starting point; for example, reuse Exynos 9820 configuration for compatible S10/Note 10-family variants.
4. Add a folder at `target/<codename>/` and update `config.sh` and `sff.sh` with the new model-specific values:

```text
target/<codename>/
├── config.sh             # Required: model, platform, firmware, partitions, and features
├── sff.sh                # Required: Samsung Floating Features
├── postinstall.edify     # Optional: custom flashable-zip post-install actions
├── debloat.sh            # Optional: device-specific app debloat list
├── overlay/              # Optional: model-specific resource overlays
└── patches/              # Optional: model-specific patches and modules
```

Do not assume that a shared motherboard or SoC means every variant can use identical files. Confirm regional firmware, model assertions, display cutout, NFC, fingerprint, charging, cameras, and other hardware separately.

5. Add or reuse platform support under `platform/<platform>/` only when the target SoC is not already supported. Keep existing target folders and the `sixteen` branch unchanged.
6. Select the target and build it from the repository root:

```bash
source buildenv.sh <codename>
m
```

7. Test the ROM on real hardware and complete the hardware test matrix for boot, display, touch, biometrics, network, audio, camera, sensors, USB, and applicable model-specific features.
8. Open a Pull Request against `seventeen` and complete the built-in [Pull Request Template](.github/pull_request_template.md). Include the target configuration, build and kernel details, shared-board relationship, known issues, and hardware test matrix.

## Credits & Attribution
Eternal One is built upon and would not be possible without the work of:
- **[ExtremeROM](https://github.com/ExtremeXT/ExtremeROM)** by **@ExtremeXT** and all ExtremeROM maintainers/contributors
- **EternityROM** project & contributors (upstream base)
- **[UN1CA](https://github.com/salvogiangri/UN1CA)** build system by **@salvogiangri**
- **[sidex15/KernelSU-Next](https://github.com/sidex15/KernelSU-Next)**, **[KernelSU-Next](https://github.com/KernelSU-Next/KernelSU-Next)** & **[simonpunk/susfs4ksu](https://gitlab.com/simonpunk/susfs4ksu)**

## License
This project is licensed under the **GNU General Public License v3.0 (GPLv3)** — see [LICENSE](LICENSE) for details, faithfully preserving upstream ExtremeROM and UN1CA licensing.
