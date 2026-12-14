<p align="center"><img src="assets/icon.png" width="72" alt=""></p>
<h1 align="center">DeskClock</h1>
<p align="center">A Windows clock you can click right through.</p>
<p align="center"><b>v1.1.4</b>　·　Windows x64　·　324.5 KiB　·　MIT　·　<a href="README.zh-CN.md">简体中文</a></p>

<p align="center"><a href="https://github.com/zzirui321-rgb/DeskClock/releases/download/v1.1.4/DeskClock-v1.1.4-win-x64.zip"><b>Download for Windows x64</b></a>　·　<a href="https://github.com/zzirui321-rgb/DeskClock/releases/tag/v1.1.4">Release notes</a></p>

[![DeskClock on light and dark backgrounds, switching to a focus timer and a Chinese date](assets/demo.gif)](https://zzirui321-rgb.github.io/DeskClock/?lang=en#film)

<p align="center"><a href="https://zzirui321-rgb.github.io/DeskClock/?lang=en#film"><b>▶ Watch the film</b></a>　·　0:36　·　v1.0 film · Music only　·　<a href="https://zzirui321-rgb.github.io/DeskClock/?lang=en">Visit the website</a></p>

## New in v1.1.4

- **A clock on every display.** Right-click the tray icon and enable Settings → Show on all displays. The default is still one clock. All displays share one tray icon, weather feed and countdown.
- **Keep one rollback copy.** Starting with v1.1.4, the updater records the backup it creates. After the next successful update, it removes the previous recorded copy only if its file ID and contents still match. Untracked, modified or locked backups stay in place.
- **Upgrading from v1.1.3?** Right-click the tray icon, choose Check for updates and confirm. On v1.1.2, look under Settings.

## Quick settings

- **Settings → Auto-hide** applies to the foreground window on the same display. Choose Off, Full screen only (default), or Maximized or full screen.
- **Weather** shows your location. Choose automatic IP lookup, search by city or district, enter latitude and longitude, or refresh now. Pin your location when using a VPN.
- **Rain intensity** uses one, two or three strokes for light, moderate or heavy rain, with darker or brighter strokes as rain intensifies. Categories follow the forecast provider.
- **Check for updates** shows release notes and package size. Daily checks are silent and optional. Confirm to download, verify SHA-256, replace the executable and restart. Finish active timers first. The folder must be writable. The previous executable and registry preferences are retained.
- From v1.0.1 or earlier, exit via the tray and replace DeskClock.exe manually. Your preferences carry over.

## First minute

Extract **DeskClock-v1.1.4-win-x64.zip** and run **DeskClock.exe**. The clock appears above your windows. You can click a browser tab or select text right through it. Look for the clock icon in the Windows notification area, including the hidden icons menu.

**Weather is on by default** and uses IP-based location at first launch. To start offline, [disable weather and update checks before opening the app](PRIVACY.md#english).

| On the tray icon | What happens |
|---|---|
| **Click** | Hide the clock. Click again to bring it back. |
| **Double-click** | Unlock the clock. Scroll over it to resize from 65% to 165%. Drag and release to lock. |
| **Right-click** | See your version, check for updates, or open Countdown, Appearance, Weather, Settings and help. |

A single click waits for your Windows double-click interval. The clock starts visible on the next launch. A countdown keeps running while hidden.

## Make it yours

- **From daylight to dark mode.** The digits pick up a subtle tint from the window behind them. Hover to fade the clock. Enable seconds for a smaller, baseline-aligned readout.
- **Arrange each clock separately.** Double-click the tray icon to unlock. Drag a clock or scroll over it to resize it. Releasing a drag locks all clocks. Tray size and opacity presets apply to all displays. A full-screen video on one display leaves the other clocks visible.
- **Time a break.** Pick 25, 10 or 5 minutes. The date line becomes a countdown and the clock pulses three times at zero. The optional hourly reminder pulses twice, silently.
- **Choose your language.** Settings → Language switches between the system default, 简体中文 and English.

## Measured on Windows 11

| v1.1.2 x64 | Local measurement |
|---|---:|
| Standalone executable | 326,144 bytes |
| Private commit | 12.11 MiB |
| Working set, including shared pages | 37.07 MiB |
| CPU time over 60 seconds | 0.031 s · 0.05% of one logical core |

A 60-second sample of the v1.1.2 build on Windows 11 build 26200, with weather loaded, seconds off and no countdown. Memory values are end-of-run readings. CPU usage is process CPU time divided by elapsed time. Results vary with display scale, background activity and hardware.

## Build from source

Install Visual Studio 2022 Build Tools with **Desktop development with C++**, the x64 toolchain and a Windows SDK. Exit DeskClock from its tray menu, then run the following in PowerShell from the source directory.

```powershell
.\build.cmd
.\DeskClock.exe
```

The script locates Visual Studio with vswhere and builds [one C++17 source file](clock.cpp) with MSVC `/W4` and a static runtime. Direct2D, DirectWrite and WinHTTP come with Windows. The EXE embeds its icon.

## Privacy & license

Weather can be disabled in **Weather → Show weather**. Read about [network requests, screen sampling and local settings](PRIVACY.md#english).

[MIT](LICENSE) covers DeskClock. Weather data by [Open-Meteo](https://open-meteo.com/) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Temperatures are rounded and codes converted to icons. The [free hosted API](https://open-meteo.com/en/terms) is for non-commercial use.
