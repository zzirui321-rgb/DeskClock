# DeskClock · 天气与隐私 / Weather and privacy

[中文说明](README.zh-CN.md) · [English README](README.md) · [English privacy notice](#english)

## 中文

**天气默认开启，首次运行即会发起 HTTPS 请求。** 右键托盘图标 → 天气 → 取消「显示天气」，即可停止后续刷新。已开始的请求可能继续完成并更新坐标缓存。隐藏时钟只影响显示。关闭天气后，时间、日期和倒计时仍可离线工作。

### 首次启动前关闭联网

在当前用户的 PowerShell 中运行下方命令，将天气和自动检查更新设为关闭，再打开 DeskClock。此命令只修改当前用户的两项偏好。

```powershell
reg.exe add "HKCU\Software\DeskClock" /v Weather /t REG_DWORD /d 0 /f
reg.exe add "HKCU\Software\DeskClock" /v AutoUpdate /t REG_DWORD /d 0 /f
```

### 位置搜索与版本检查

**天气** 可选择 IP 自动定位或手动搜索。点击搜索时，地名会发送至 [Open-Meteo 地理编码服务](https://open-meteo.com/en/docs/geocoding-api)。坐标在本地解析。应用手动位置后不再查询 IP，天气开启时仍会将坐标发给预报服务。立即刷新会按当前模式重新定位或使用固定坐标。

**设置 → 每天检查更新** 默认开启，独立于天气。启动约 15 秒后检查，自动请求间隔至少 24 小时。手动检查不受此限制。GitHub 收到常规 HTTPS 信息，包括出口 IP 和程序版本，不接收天气坐标。只有确认后才会从 GitHub 下载便携包。校验值来自同一个 GitHub Release，不能替代独立的代码签名。`City`、`AutoUpdate` 和上次检查时间 `LastCheck` 保存在下述注册表项中。

### 哪些数据会离开设备

| 服务 | 用途与频率 | 可见信息 |
|---|---|---|
| [GeoJS](https://www.geojs.io/privacy/) | 启动时估算位置，成功后约每 6 小时重新定位 | 请求的出口 IP 和常规 HTTPS 请求信息 |
| [ipwho.is](https://ipwhois.io/privacy) | 主接口请求或解析失败时备用 | 同上 |
| [Open-Meteo](https://open-meteo.com/en/terms) | 启动、开启天气时及约每 30 分钟获取当前气温和天气代码 | 出口 IP、经纬度（小数点后 4 位）、自动时区参数及常规请求信息 |

请求使用 Windows 系统代理设置，用户代理为 `DeskClock/1.1.4`。IP 定位可能对应代理、VPN 或运营商出口。DeskClock 不调用 GPS。两家定位服务都失败时，程序会尝试上次缓存的位置。没有有效位置或天气请求失败时，天气栏自动隐藏。第三方各自管理请求日志，详情见上表链接。

### 本机保存与清理

- `HKCU\Software\DeskClock` 保存偏好、各显示器的设备标识和布局，以及最近的 `Lat`、`Lon`。坐标乘以 10000 后四舍五入，按有符号 32 位整数存入 DWORD。关闭天气后缓存仍保留。
- 从 v1.1.4 起，更新器在同一注册表项下按程序路径记录最近一次备份的版本、编号、文件标识和 SHA-256，仅在本机使用。下次更新成功后，只清理标识和内容都匹配的上一份受管备份。更早版本留下的未登记备份会保留。
- 要清除位置，先关闭天气并退出程序，再在注册表编辑器中删除该项下的 `City`、`Lat`、`Lon` 和存在时的 `ManualLocation`。重新开启天气会再次定位。
- 要指定位置，退出程序，填入有效的 `Lat`、`Lon`，设置 DWORD `ManualLocation=1`。这会跳过 IP 定位，天气请求仍会把指定坐标发送给 Open-Meteo。手动模式下坐标无效时不显示天气。改为 0 并重启可恢复自动定位。
- 自适应颜色在本机内存中读取时钟矩形内的屏幕像素，按透明区域估算亮度与色调。最大化和全屏判断在本机读取窗口信息。程序不保存或上传屏幕图像，也不发送使用统计。
- 启用开机自启会在 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 写入 `DeskClock`。移除程序前可先从菜单关闭自启。

## English

**Weather is on by default. HTTPS requests begin at first launch.** Clear **Weather → Show weather** in the tray menu to stop future refreshes. A request already in progress can finish and update the cache. Hiding the clock only changes visibility. Time, date and countdowns work offline.

For an offline first launch, run both PowerShell commands above. They disable weather and daily update checks for the current user.

### Location search and update checks

In **Weather**, choose IP lookup or search manually. Search sends the place name to [Open-Meteo Geocoding](https://open-meteo.com/en/docs/geocoding-api). Coordinates are parsed locally. A pinned location skips IP lookup. With weather enabled, the forecast service receives the coordinates. Refresh now repeats IP lookup in automatic mode or uses your pinned coordinates.

**Settings → Check daily for updates** defaults to on independently of weather. Automatic checks start after about 15 seconds and run at most once per 24 hours. Manual checks are available anytime. GitHub receives normal HTTPS metadata, including your egress IP and app version, without weather coordinates. Only confirmation starts a package download. A digest from the same GitHub release does not provide independent code signing. The key below stores `City`, `AutoUpdate` and the last check time `LastCheck`.

### Network requests

| Provider | Purpose and cadence | Data visible to the provider |
|---|---|---|
| [GeoJS](https://www.geojs.io/privacy/) | Estimate location at launch and about six hours after each successful lookup | Public egress IP and ordinary HTTPS request metadata |
| [ipwho.is](https://ipwhois.io/privacy) | Fallback if the primary lookup or parsing fails | Same as above |
| [Open-Meteo](https://open-meteo.com/en/terms) | Current temperature and weather code at startup, when enabled and about every 30 minutes | Egress IP, latitude and longitude to four decimals, automatic time zone parameter and request metadata |

DeskClock uses Windows proxy settings and the user agent `DeskClock/1.1.4`. A VPN, proxy or carrier can affect the estimate. The app does not use GPS. If both lookups fail, DeskClock tries cached coordinates. Missing coordinates or an unavailable forecast hide the weather field. The linked providers manage their own request logs.

### Local data and controls

- Preferences, monitor identifiers, per-display layout and the latest `Lat` and `Lon` live under `HKCU\Software\DeskClock`. Coordinates are rounded after multiplication by 10,000 and stored as signed 32-bit values in DWORDs. Disabling weather leaves the cache in place.
- Starting with v1.1.4, the updater records the latest backup version, index, file ID and SHA-256 under the executable path in this registry key. These details stay local. After the next successful update, only the previously recorded backup with matching identity and contents is removed. Untracked backups from earlier versions are kept.
- To clear the cache, turn weather off, exit and remove `City`, `Lat`, `Lon` and, if present, `ManualLocation` from this key in Registry Editor. Re-enabling weather starts a new lookup.
- To pin a location, exit, supply valid `Lat` and `Lon` values and set DWORD `ManualLocation=1`. Valid manual coordinates skip IP lookup and are sent to Open-Meteo. Invalid manual coordinates hide the weather. Set the flag to 0 and restart to resume automatic location.
- Adaptive color samples the clock's screen rectangle in local memory. Maximized and full-screen detection reads local window information. DeskClock does not save or upload screen images or send usage analytics.
- Start with Windows creates the `DeskClock` entry under `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. Disable it from the menu before removing the app.

## Weather data / 天气数据

[Open-Meteo](https://open-meteo.com/) · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Temperatures are rounded to whole degrees Celsius. Weather codes are mapped to icons and translated labels. 气温取整为摄氏度，天气代码转换为图标和双语文字。The hosted free API is for non-commercial use. 免费托管接口限非商业用途。[Service terms / 服务条款](https://open-meteo.com/en/terms)
