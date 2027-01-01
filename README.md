# TSU (Tesla System Utilities)

[English](README.md) · [简体中文](README.zh-CN.md)

**System Utilities & Xiaomi CarWith (ICCOA CarLink) Suite for 2021 Tesla Model 3 (Intel Atom / MCU2, firmware `2026.300.12`).**

> [!IMPORTANT]
> **Supported Hardware & Firmware:** Validated **only** on **2021 Tesla Model 3, Intel Atom (MCU2), firmware `2026.300.12`**. Do **not** install on AMD Ryzen (MCU3) or other firmware versions. Zero rootfs writes, `dm-verity` untouched, `QtCar` & `QtCarServer` remain in factory `AppArmor (enforce)`, and all ELFs are verified `0 YMM/ZMM`. No root exploits or private keys are provided.

## Screenshots

- CarWith Home (Dark / Light): `docs/images/preview-home-dark.png`, `docs/images/preview-home-light.png`
- TSU Settings & Advanced Tweaks: `docs/images/preview-settings-dark.png`, `docs/images/preview-settings-advanced.png`, `docs/images/preview-settings-keypad.png`

## Key Features

- **Intel Atom Performance Optimization**: 1G/1.5G/2G browser memory tiers, 512MB cache boost, adblock, 1.22× zoom/session restore, one-click PageCache cleanup, Goldmont AES-NI + Intel VAAPI hardware video decode, lazy idle-closing ALSA audio.
- **Sentry Remote Live View & 60MB/15-min Data Limit Bypass**: CN region unlock via `/tmp` bind-mounted `libQtCarVAPI.so.1.0.0` + 9-site in-memory `QtCarServer` patches (`WebcamManager::dataLimitReached` & `summonParkLimitReached` bypassed).
- **Summon 15m Leash & Underground Drift Bypass (`summon_1000m`)**: Pure car-side 3-layer bypass (GUI 1000m + VAPI `PhoneLocationStatusMessage` proximity sync + `QtCarServer` distance/accuracy gates) while keeping `SummonGoalMessage` untouched.
- **Drive-Mode Entertainment & Driving Tweaks**: Theater in Drive, Vohico in Drive, Game in Drive, Horn in Drive, Seat Adjust, Autopark UI unlock, Auto-Shift, AP Speed Limit, FSD Control & Traffic Light/Stop Sign controls, Atom Native Fullscreen UI.
- **In-Memory OTA Blocker & QtCar Anti-Reboot**: 5-point in-memory OTA suppression + `va.tesla.cn` hosts overlay + `CarConfigChangeProcessRestarter` patch.
- **Standalone Windows Installer/Uninstaller**: [`releases/TSU-Manager.exe`](releases/TSU-Manager.exe) ([SHA-256](releases/TSU-Manager.exe.sha256)) with built-in About dialog.

## Disclaimer

For personal learning and research only. Tested solely on 2021 Model 3 Intel Atom (`2026.300.12`). All enhancements are used at your own risk—keep the vehicle in line of sight during Summon and obey all traffic laws. The author (**一缕微光**) assumes no liability. Free and open-source under GPL-3.0; commercial resale is prohibited.

## Support the Author

<p align="left">
  <img src="docs/images/sponsor_qr.png" width="240" alt="Sponsor QR - 一缕微光">
</p>
