<p align="center"><img src="assets/icon.png" width="72" alt=""></p>
<h1 align="center">DeskClock</h1>
<p align="center">抬眼看时间，鼠标照常点到下面的窗口。</p>
<p align="center"><b>v1.0.1</b>　·　Windows x64　·　248 KiB　·　MIT　·　<a href="README.md">English</a></p>

<p align="center"><a href="https://github.com/zzirui321-rgb/DeskClock/releases/download/v1.0.1/DeskClock-v1.0.1-win-x64.zip"><b>下载 Windows x64 便携版</b></a>　·　<a href="https://github.com/zzirui321-rgb/DeskClock/releases/tag/v1.0.1">版本说明</a></p>

[![点击播放 DeskClock 宣传片，晨光中的山湖上方悬浮着桌面时钟](assets/DeskClock-Cover.jpg)](https://zzirui321-rgb.github.io/DeskClock/?lang=zh#film)

<p align="center"><a href="https://zzirui321-rgb.github.io/DeskClock/?lang=zh#film"><b>▶ 观看宣传片</b></a>　·　36 秒　·　v1.0 纯音乐版　·　<a href="https://zzirui321-rgb.github.io/DeskClock/?lang=zh">访问官网</a></p>

**v1.0.1**　移动提示更小，拖到屏幕边缘松手后不再回弹。时钟被盖住时会自动恢复置顶，不抢焦点。

## 第一分钟

解压 **DeskClock-v1.0.1-win-x64.zip**，双击 **DeskClock.exe**。时钟默认置顶并锁定，即使它覆盖了网页标签或一段文字，你也可以直接点击或选中下面的内容。操作入口在任务栏右侧的时钟图标里，找不到时先展开隐藏图标。

**天气默认开启**，首次启动会根据公网 IP 估算位置。想从第一次运行就离线使用，可以[提前关闭天气](PRIVACY.md#中文)。

| 操作托盘图标 | 效果 |
|---|---|
| **单击** | 隐藏时钟，再点一次恢复。 |
| **双击** | 解锁位置。把鼠标移到时钟上，滚轮缩放至 65%–165%，拖动松手即锁定。 |
| **右键** | 打开倒计时、外观、设置和使用说明。 |

单击会等待 Windows 的双击判定时间。隐藏期间倒计时继续运行，下次启动时钟会重新显示。

## 让它适合你的桌面

- **亮色文档，深色编辑器。** 数字会随底色调整明暗和色调，鼠标移上去时自动淡出。打开秒数后，较小的秒数与主时间底部对齐。
- **两块屏幕，各有习惯。** 把时钟移到另一块屏，单独调整位置、大小和透明度，切回来时自动恢复。副屏视频全屏时，主屏时钟依然可见。
- **专注或休息。** 选择 25、10 或 5 分钟，日期行会变成倒计时。结束时轻闪三次，整点提醒轻闪两次。整点提醒可在设置里关闭。
- **即时切换语言。** 右键 → 设置 → 语言，可选跟随系统、简体中文或 English。

## Windows 11 实测

| v1.0.1 x64 | 本机数据 |
|---|---:|
| 单个可执行文件 | 253,952 字节 |
| 专用提交内存 | 11.75 MiB |
| 工作集（含共享页面） | 34.43 MiB |
| 60 秒累计 CPU 时间 | 0.359 秒 · 约占一个逻辑核心的 0.60% |

这是修复版在 Windows 11 Build 26200 上的一次 60 秒采样，天气已加载、秒数关闭、倒计时停止。内存取采样结束时的读数，CPU 比例按进程累计 CPU 时间除以实际采样时长计算。显示缩放、背景变化和硬件都会影响结果。

## 自行构建

安装 Visual Studio 2022 Build Tools，选择「使用 C++ 的桌面开发」、x64 工具链和 Windows SDK。先从托盘退出正在运行的 DeskClock，再在源码目录打开 PowerShell。

```powershell
.\build.cmd
.\DeskClock.exe
```

脚本通过 vswhere 找到编译环境，以 MSVC `/W4` 编译[单文件 C++17 源码](clock.cpp)。运行库静态链接，图标嵌入 EXE。Direct2D、DirectWrite 和 WinHTTP 均由 Windows 提供。

## 隐私与许可

右键 → 外观 → 取消「显示天气」，即可停止后续天气刷新。[查看网络请求、屏幕取色和本机数据说明](PRIVACY.md#中文)

DeskClock 使用 [MIT 许可](LICENSE)。天气数据来自 [Open-Meteo](https://open-meteo.com/)，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 提供。程序会将气温取整，把天气代码转为图标。[免费托管接口](https://open-meteo.com/en/terms)限非商业用途。
