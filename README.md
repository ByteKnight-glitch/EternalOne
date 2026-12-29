<h1 align="center">Eternal One 9.0</h1>

<p align="center">
  <a href="https://github.com/ByteKnight-glitch/EternalOne/blob/seventeen/LICENSE"><img loading="lazy" src="https://img.shields.io/github/license/ByteKnight-glitch/EternalOne?style=for-the-badge&logo=github"/></a>
  <a href="https://github.com/ByteKnight-glitch/EternalOne/commits/seventeen"><img loading="lazy" src="https://img.shields.io/github/last-commit/ByteKnight-glitch/EternalOne/seventeen?style=for-the-badge"/></a>
</p>

<p align="center"><strong>Eternal One 9.0</strong> is a custom <strong>One UI 9.0 (Android 17 / SDK 37)</strong> port for the <strong>Samsung Galaxy Note 10+ Exynos (<code>SM-N975F</code> / <code>d2s</code>)</strong>, built on the UN1CA / ExtremeROM build system.</p>

---

## Overview
- **OS / Base:** One UI 9.0 (Android 17, SDK 37) ported from **Galaxy S25 FE (`SM-S731B/EUX`, `S731BXXSBCZK3`)**
- **Target Device:** Samsung Galaxy Note 10+ Exynos (`SM-N975F` / `d2s`, Exynos 9825)
- **Kernel:** [EternalOne-Kernel-exynos9820 (`oneui9`)](https://github.com/ByteKnight-glitch/EternalOne-Kernel-exynos9820) — Linux `4.14.356` with Android 17 BPF backports & `sidex15/KernelSU-Next` (`legacy-susfs-v2`)
- **Active Branch:** `seventeen` (One UI 9.0 / Android 17). The previous One UI 8.5 base is preserved untouched on `sixteen`.

## Highlights & Fixes
- **Full One UI 9.0 (Android 17) Bringup:** Fixed `/dev/ion` SELinux labeling (`ion_device`) for Exynos 9825 Gralloc2/HWC display rendering, graphics backend props (`skiaglthreaded` / Vulkan HWUI), and default `433 dp` minimum width (`399/532 dpi`).
- **One UI 9.0 Samsung Camera (`SM-S731B`):** Full native One UI 9.0 Camera app adapted for Note 10+ (`0.5x` Ultra-Wide, `1x` Wide, `2x`/`4x`/`10x` Zoom, Portrait, Night Mode, and Single Take) via updated `camera-feature.xml` and One UI 9.0 `VENDOR_LIB_INFO` nodes (`llhdr.arcsoft.v4`, `mfhdr.arcsoft.v4`, `image_codec.samsung.v2`, `hifills.mpi.v1`, `ai_clear_zoom.arcsoft.v2`, `scene_detection.samsung.v1`).
- **Bluetooth Pairing Persistence (`BT_VK_SHIM`):** Custom lightweight `libvkmanager.so` shim persisting Bluetooth VaultKeeper keys across reboots without breaking `com.android.bt.apex`.
- **Stability & DeKnox:** Rebased KnoxGuard removal (`0002-Nuke-KnoxGuardService.patch`), fixed `com.sec.android.sdhms` `SiopExpression` NPE & suppressed SSRM warning dialog, and restored stock `libengmode_server.so` to eliminate `SCREEN_OFF` system ANRs.

## Credits & Attribution
Eternal One is built upon and would not be possible without the work of:
- **[ExtremeROM](https://github.com/ExtremeXT/ExtremeROM)** by **@ExtremeXT** and all ExtremeROM maintainers/contributors
- **[EternityROM](https://github.com/ByteKnight-glitch/EternalOne)** base & Exynos 9820/9825 port work
- **[UN1CA](https://github.com/salvogiangri/UN1CA)** build system by **@salvogiangri**
- **[sidex15/KernelSU-Next](https://github.com/sidex15/KernelSU-Next)** & **KernelSU-Next** contributors

## License
This project is licensed under the **GNU General Public License v3.0 (GPLv3)** — see [LICENSE](LICENSE) for details, faithfully preserving upstream ExtremeROM and UN1CA licensing.
