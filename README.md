<p align="center"><img src="assets/icon.png" width="72" alt=""></p>
<h1 align="center">DeskClock</h1>
<p align="center">A Windows clock you can click right through.</p>
<p align="center"><b>v1.1.2</b>　·　Windows x64　·　318.5 KiB　·　MIT　·　<a href="README.zh-CN.md">简体中文</a></p>

<p align="center"><a href="https://github.com/zzirui321-rgb/DeskClock/releases/download/v1.1.2/DeskClock-v1.1.2-win-x64.zip"><b>Download for Windows x64</b></a>　·　<a href="https://github.com/zzirui321-rgb/DeskClock/releases/tag/v1.1.2">Release notes</a></p>

[![DeskClock on light and dark backgrounds, switching to a focus timer and a Chinese date](assets/demo.gif)](https://zzirui321-rgb.github.io/DeskClock/?lang=en#film)

<p align="center"><a href="https://zzirui321-rgb.github.io/DeskClock/?lang=en#film"><b>▶ Watch the film</b></a>　·　0:36　·　v1.0 film · Music only　·　<a href="https://zzirui321-rgb.github.io/DeskClock/?lang=en">Visit the website</a></p>

## New in v1.1.2

- **Place search**　Press Enter to search, then Enter on a selected result to apply it. Edit the query to search again. All place names are handled the same way.
- **Backups and exit**　Updates number new backups when a filename is taken. On slow networks, the tray icon now disappears as soon as you exit.
- **Upgrading from v1.1.1**　Right-click the tray icon, choose Settings → Check for updates and confirm. If an existing backup blocks the old updater, exit and replace the executable manually. Keep your backup.

## Quick settings

- **Settings → Auto-hide** applies to the foreground window on the same display. Choose Off, Full screen only (default), or Maximized or full screen.
- **Weather** shows your location. Choose automatic IP lookup, search by city or district, enter latitude and longitude, or refresh now. Pin your location when using a VPN.
- **Rain intensity** uses one, two or three strokes for light, moderate or heavy rain, with darker or brighter strokes as rain intensifies. Categories follow the forecast provider.
- **Settings → Check for updates** shows release notes and package size. Daily checks are silent and optional. Confirm to download, verify SHA-256, replace the executable and restart. Finish active timers first. The folder must be writable. The previous executable and registry preferences are retained.
- From v1.0.1 or earlier, exit via the tray and replace DeskClock.exe manually. Your preferences carry over.

## First minute

Extract **DeskClock-v1.1.2-win-x64.zip** and run **DeskClock.exe**. The clock appears above your windows. You can click a browser tab or select text right through it. Look for the clock icon in the Windows notification area, including the hidden icons menu.

**Weather is on by default** and uses IP-based location at first launch. To start offline, [disable weather and update checks before opening the app](PRIVACY.md#english).

| On the tray icon | What happens |
|---|---|
| **Click** | Hide the clock. Click again to bring it back. |
| **Double-click** | Unlock the clock. Scroll over it to resize from 65% to 165%. Drag and release to lock. |
| **Right-click** | Open Countdown, Appearance, Weather, Settings and help. |

A single click waits for your Windows double-click interval. The clock starts visible on the next launch. A countdown keeps running while hidden.

## Make it yours

- **From daylight to dark mode.** The digits pick up a subtle tint from the window behind them. Hover to fade the clock. Enable seconds for a smaller, baseline-aligned readout.
- **One clock, two desks.** Move the clock to another display and set its size, opacity and position there. Each display remembers its settings. Full-screen video on another monitor leaves your clock visible.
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
