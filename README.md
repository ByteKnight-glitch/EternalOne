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
  - **GKI 2.0 Forward-Port (`5.10-gki-research`, `r108`):** Live-booting Linux `5.10.276` GKI 2.0 with Display, GPU, Audio, Camera (`fimc-is2`/SMFC/GDC/OIS), Sensors (`SSP/BBD`), Vibration (`CS40L2X`), Wi-Fi 6, Modem, `ksmbd` Storage Share, `KernelSU-Next` + `SuSFS v2.4.0` + ThinLTO
- **Active Branch:** `seventeen` (One UI 9.0 / Android 17). The previous One UI 8.5 base is preserved untouched on `sixteen`.

## Highlights & Fixes
- **Full One UI 9.0 (Android 17) Bringup:** Fixed `/dev/ion` SELinux labeling (`ion_device`), patched `libui.so` Gralloc2Mapper API 37 guards for Exynos 9825 HWC display rendering, configured `skiaglthreaded` / Vulkan HWUI graphics props, and set `433 dp` default minimum width (`399/532 dpi`).
- **One UI 9.0 Samsung Camera (`SM-S731B`):** Full native One UI 9.0 Camera app adapted for Note 10+ (`0.5x` Ultra-Wide, `1x` Wide, `2x`/`4x`/`10x` Zoom, Portrait, Night Mode, and Single Take) via updated `camera-feature.xml` and One UI 9.0 `VENDOR_LIB_INFO` nodes (`llhdr.arcsoft.v4`, `mfhdr.arcsoft.v4`, `image_codec.samsung.v2`, `hifills.mpi.v1`, `ai_clear_zoom.arcsoft.v2`, `scene_detection.samsung.v1`).
- **Face Recognition (`FaceBridge` Stage 3 + `face_cam_helper`):** Custom TEEGRIS 3.1 `libFaceService.so` HIDL 3.0 bridge paired with `face_cam_helper` (Camera2 NDK front-camera NV21 streamer over `@face_cam_helper`).
- **Hardware Video Encoding Priority:** Enabled `debug.stagefright.omx_default_rank=0` to prioritize Exynos MFC hardware OMX encoders over software Codec2.
- **Custom OLED Bootlogo (`up_param`):** Samsung Galaxy Note 10+ `with Galaxy AI` OLED splash (`1440p` & `1080p`) while preserving the stock Download Mode (`warning.jpg`) screen.
- **Bluetooth Pairing Persistence (`BT_VK_SHIM`):** Custom lightweight `libvkmanager.so` shim persisting Bluetooth VaultKeeper keys across reboots without breaking `com.android.bt.apex`.
- **Stability & DeKnox:** Rebased KnoxGuard removal (`0002-Nuke-KnoxGuardService.patch`), fixed `com.sec.android.sdhms` `SiopExpression` NPE & suppressed SSRM warning dialog, and restored stock `libengmode_server.so` to eliminate `SCREEN_OFF` system ANRs.

## Contributing / Porting to Other Devices
Community device ports are welcome! Open a Pull Request against `seventeen` using the built-in [Pull Request Template](.github/pull_request_template.md) with your device's `target/<codename>/` configuration and hardware test matrix.

## Credits & Attribution
Eternal One is built upon and would not be possible without the work of:
- **[ExtremeROM](https://github.com/ExtremeXT/ExtremeROM)** by **@ExtremeXT** and all ExtremeROM maintainers/contributors
- **EternityROM** project & contributors (upstream base)
- **[UN1CA](https://github.com/salvogiangri/UN1CA)** build system by **@salvogiangri**
- **[sidex15/KernelSU-Next](https://github.com/sidex15/KernelSU-Next)**, **[KernelSU-Next](https://github.com/KernelSU-Next/KernelSU-Next)** & **[simonpunk/susfs4ksu](https://gitlab.com/simonpunk/susfs4ksu)**

## License
This project is licensed under the **GNU General Public License v3.0 (GPLv3)** — see [LICENSE](LICENSE) for details, faithfully preserving upstream ExtremeROM and UN1CA licensing.
