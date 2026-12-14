<p align="center"><img src="assets/icon.png" width="72" alt=""></p>
<h1 align="center">DeskClock</h1>
<p align="center">抬眼看时间，鼠标照常点到下面的窗口。</p>
<p align="center"><b>v1.1.4</b>　·　Windows x64　·　324.5 KiB　·　MIT　·　<a href="README.md">English</a></p>

<p align="center"><a href="https://github.com/zzirui321-rgb/DeskClock/releases/download/v1.1.4/DeskClock-v1.1.4-win-x64.zip"><b>下载 Windows x64 便携版</b></a>　·　<a href="https://github.com/zzirui321-rgb/DeskClock/releases/tag/v1.1.4">版本说明</a></p>

[![DeskClock 在浅色和深色背景间切换，展示专注倒计时与中文日期](assets/demo.gif)](https://zzirui321-rgb.github.io/DeskClock/?lang=zh#film)

<p align="center"><a href="https://zzirui321-rgb.github.io/DeskClock/?lang=zh#film"><b>▶ 观看宣传片</b></a>　·　36 秒　·　v1.0 纯音乐版　·　<a href="https://zzirui321-rgb.github.io/DeskClock/?lang=zh">访问官网</a></p>

## v1.1.4 更新

- **每块屏幕都有时钟。** 右键托盘图标，勾选「设置 → 在所有显示器上显示」。默认仍只显示一个时钟。所有屏幕共用一个托盘图标、天气和倒计时。
- **自动保留上一版。** 从 v1.1.4 开始，更新器会登记自己创建的备份。下次升级成功后，仅清理文件标识和内容都匹配的上一份备份。未登记、已修改或被占用的文件会保留。
- **从 v1.1.3 升级。** 右键托盘图标，选择「检查更新」并确认安装。v1.1.2 的入口在「设置」中。

## 常用设置

- **设置 → 自动隐藏**　只看时钟所在屏幕的前台窗口。可选「关闭」「仅全屏」（默认）或「最大化或全屏」。
- **天气**　查看当前地点，切换 IP 定位、手动搜索或立即刷新。支持城市、区县、拼音和“纬度, 经度”。代理出口不在本地时，建议固定位置。
- **雨势**　一道、两道、三道雨线分别代表小雨、中雨和大雨，雨线随雨势加深。强度来自预报服务的天气代码。
- **检查更新**　默认每天静默检查一次，可关闭。确认版本、说明和大小后才下载，校验 SHA-256 后替换程序并重启。请先结束倒计时，程序目录需要可写。保留旧版备份和注册表偏好。
- 从 v1.0.1 或更早版本升级时，请先从托盘退出，再手动替换 DeskClock.exe。原有偏好会保留。

## 第一分钟

解压 **DeskClock-v1.1.4-win-x64.zip**，双击 **DeskClock.exe**。时钟默认置顶并锁定，即使它覆盖了网页标签或一段文字，你也可以直接点击或选中下面的内容。操作入口在任务栏右侧的时钟图标里，找不到时先展开隐藏图标。

**天气默认开启**，首次启动会根据公网 IP 估算位置。想从第一次运行就离线使用，可以[提前关闭天气与更新检查](PRIVACY.md#中文)。

| 操作托盘图标 | 效果 |
|---|---|
| **单击** | 隐藏时钟，再点一次恢复。 |
| **双击** | 解锁位置。把鼠标移到时钟上，滚轮缩放至 65%–165%，拖动松手即锁定。 |
| **右键** | 查看版本、检查更新，打开倒计时、外观、天气、设置和使用说明。 |

单击会等待 Windows 的双击判定时间。隐藏期间倒计时继续运行，下次启动时钟会重新显示。

## 让它适合你的桌面

- **亮色文档，深色编辑器。** 数字会随底色调整明暗和色调，鼠标移上去时自动淡出。打开秒数后，较小的秒数与主时间底部对齐。
- **每块屏幕，独立布局。** 双击托盘图标解锁，在任一时钟上拖动或滚轮缩放。松手后所有时钟重新锁定。托盘中的尺寸和透明度预设适用于所有时钟。副屏视频全屏时，主屏时钟依然可见。
- **专注或休息。** 选择 25、10 或 5 分钟，日期行会变成倒计时。结束时轻闪三次，整点提醒轻闪两次。整点提醒可在设置里关闭。
- **即时切换语言。** 右键 → 设置 → 语言，可选跟随系统、简体中文或 English。

## Windows 11 实测

| v1.1.2 x64 | 本机数据 |
|---|---:|
| 单个可执行文件 | 326,144 字节 |
| 专用提交内存 | 12.11 MiB |
| 工作集（含共享页面） | 37.07 MiB |
| 60 秒累计 CPU 时间 | 0.031 秒 · 约占一个逻辑核心的 0.05% |

这是 v1.1.2 在 Windows 11 Build 26200 上的一次 60 秒采样，天气已加载、秒数关闭、倒计时停止。内存取采样结束时的读数，CPU 比例按进程累计 CPU 时间除以实际采样时长计算。显示缩放、背景变化和硬件都会影响结果。

## 自行构建

安装 Visual Studio 2022 Build Tools，选择「使用 C++ 的桌面开发」、x64 工具链和 Windows SDK。先从托盘退出正在运行的 DeskClock，再在源码目录打开 PowerShell。

```powershell
.\build.cmd
.\DeskClock.exe
```

脚本通过 vswhere 找到编译环境，以 MSVC `/W4` 编译[单文件 C++17 源码](clock.cpp)。运行库静态链接，图标嵌入 EXE。Direct2D、DirectWrite 和 WinHTTP 均由 Windows 提供。

## 隐私与许可

右键 → 天气 → 取消「显示天气」，即可停止后续天气刷新。[查看网络请求、屏幕取色和本机数据说明](PRIVACY.md#中文)

DeskClock 使用 [MIT 许可](LICENSE)。天气数据来自 [Open-Meteo](https://open-meteo.com/)，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 提供。程序会将气温取整，把天气代码转为图标。[免费托管接口](https://open-meteo.com/en/terms)限非商业用途。
