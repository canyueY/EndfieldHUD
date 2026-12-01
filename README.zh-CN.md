# EndfieldHUD

<a href="https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20"><img src="docs/media/readme/panels/hero.zh-cn.png" alt="EndfieldHUD" width="100%"></a>

<p align="center">
  <a href="https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20"><img src="docs/media/readme/panels/button-release.png" alt="最新版本 v1.3.1" height="36"></a>
  <a href="LICENSE"><img src="docs/media/readme/panels/button-license.png" alt="许可证：MIT" height="36"></a>
  <a href="https://github.com/canyueY/EndfieldHUD/issues"><img src="docs/media/readme/panels/button-feedback.zh-cn.png" alt="反馈问题或提出建议" height="36"></a>
</p>

<p align="center">
  <a href="README.md"><img src="docs/media/readme/panels/lang-en.png" alt="English" height="36"></a>
  <a href="README.zh-CN.md"><img src="docs/media/readme/panels/lang-zh-cn-active.png" alt="简体中文" height="36"></a>
  <a href="README.zh-TW.md"><img src="docs/media/readme/panels/lang-zh-tw.png" alt="繁體中文" height="36"></a>
  <a href="README.ja.md"><img src="docs/media/readme/panels/lang-ja.png" alt="日本語" height="36"></a>
  <a href="README.ko.md"><img src="docs/media/readme/panels/lang-ko.png" alt="한국어" height="36"></a>
</p>

EndfieldHUD 是一款受《明日方舟：终末地》启发的桌面 HUD。Windows 开始菜单版把应用启动与搜索放在左侧，把便笺、文件架、音乐和系统状态等工具放在右侧。在当前窗口上打开 HUD，就能直接切换到需要的功能。

- **首页搜索**支持已安装应用、已索引的本机文件、Windows 设置、HUD 模块和待办，也支持拼音首字母与快速计算。
- **待办**可设置优先级和提醒，可导出 `.ics` 在 Windows 日历中导入。安装版支持 Windows 系统通知。
- **Clash 面板**连接兼容控制器后，可切换代理节点并查看规则、连接和日志。
- **界面语言**支持简体中文、繁體中文、English、日本語和 한국어。

<a name="installation"></a>

## 安装 Windows 版

Build 20 面向 **Windows 11 x64**。运行安装程序，或解压便携版后打开 `EndfieldHUD.exe`。从系统托盘或按 <kbd>Ctrl</kbd> + <kbd>`</kbd> 打开 HUD，快捷键可在应用内修改。

[下载安装版（EXE）](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-setup.exe) · [下载便携版（ZIP）](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-portable.zip) · [SHA-256 校验文件](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-SHA256SUMS.txt) · [发布说明](https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20)

仓库也保留了 [macOS 版源码](Sources)。本次发布提供 Windows 安装包和便携包。

<img src="docs/media/readme/panels/sub-linux.zh-cn.png" alt="Linux：Hyprland / 社区移植版" width="100%">

<a href="https://github.com/OctoberPrayRain/HyprEndfield"><img src="docs/media/readme/panels/banner-linux.png" alt="Linux：适用于 Hyprland 的 HyprEndfield" width="100%"></a>

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-download.zh-cn.png" alt="下载" width="112"></td>
<td><a href="https://github.com/OctoberPrayRain/HyprEndfield"><b>HyprEndfield</b></a>（作者：<a href="https://github.com/OctoberPrayRain">OctoberPrayRain</a>）</td>
</tr>
</table>

> [!WARNING]
> HyprEndfield 是 OctoberPrayRain 制作的社区移植版，不是我制作的。请自行承担使用风险，因使用它造成的任何损失我概不负责

<br>

<img src="docs/media/readme/panels/sub-using.zh-cn.png" alt="使用 HUD" width="100%">

![HUD 展开与收起](docs/media/readme/opening.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-controls.zh-cn.png" alt="操作" width="112"></td>
<td>用两侧按钮切换功能，右侧可滚动。<b>Esc</b> 会先退出编辑，再关闭 HUD。关闭 HUD 后应用仍会运行；点击红色电源按钮或右键菜单栏处的图标可以退出应用</td>
</tr>
</table>

<br>

<img src="docs/media/readme/panels/section-02-require.zh-cn.png" alt="//系统要求" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-mac.zh-cn.png" alt="Mac" width="112"></td>
<td>苹果 M 系列芯片：<b>macOS 11+</b>。Intel：<b>macOS 10.15.4+</b>。部分功能需要更新的系统或支持的硬件</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-windows.zh-cn.png" alt="Windows" width="112"></td>
<td><b>Windows 11 64 位（x64）</b>，不支持 Windows 10 和 ARM64。需要支持 Direct3D 11 的显卡，以及大约 64 MiB 磁盘空间</td>
</tr>
</table>

<img src="docs/media/readme/panels/sub-permissions.zh-cn.png" alt="权限：用到时再允许" width="100%">

用到相关功能时，再允许它需要的权限：

| 权限 | 用来做什么 |
| --- | --- |
| **辅助功能** | 让工作模式通过控制中心切换 macOS 专注模式。不授权也能用计时器 |
| **系统音频录制** | macOS 14.2+ 的实验性独立应用音量控制。不会保存音频 |
| **自动化** | 在 macOS 提示时，允许控制支持的音乐应用 |
| **通知** | 更新提醒和日历提醒 |
| **文件与文件夹** | 打开你选择的文件、图片和视频 |

> [!TIP]
> 权限可以在**系统设置 → 隐私与安全性**里查看；通知有单独的设置页面

<br>

<img src="docs/media/readme/panels/section-03-functions.zh-cn.png" alt="//功能" width="100%">

![切换 HUD 功能](docs/media/readme/modules.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<img src="docs/media/readme/panels/sub-desk.zh-cn.png" alt="桌面工具" width="100%">

| 工具 | 可以做什么 |
| --- | --- |
| [**便笺**](docs/notes-canvas.md) | 写字、画画、待办列表，还能添加图片或视频。把面板固定后切换到别的模块不会消失 |
| [**文件暂存架**](docs/file-shelf.md) | 拖入、预览文件，还能再拖出来。原文件保留在原本的位置 |
| [**剪贴板**](docs/clipboard-cache.md) | 滚动查看最近复制的文字、链接、图片和文件。退出应用后清空历史 |
| [**档案库**](docs/archive.md) | 按自己的分类保存文档，支持富文本和图片、视频 |
| [**应用快捷方式**](docs/app-shortcuts.md) | 添加自己的应用，自定义名称和图标 |

<img src="docs/media/readme/panels/sub-media.zh-cn.png" alt="影音阅读" width="100%">

| 工具 | 可以做什么 |
| --- | --- |
| [**阅读器**](docs/reader.md) | 看小说和 PDF，加书签，放大页面 |
| [**影像加工**](docs/media-assembly.md) | 裁剪、调整图片和视频，添加滤镜和贴纸 |
| [**投影**](docs/projection.md) | 在全屏画布上画画，也可以打开点阵背景 |
| [**当前播放**](docs/now-playing.md) | 看专辑封面和可用的歌词，控制播放 |

<img src="docs/media/readme/panels/sub-system.zh-cn.png" alt="系统" width="100%">

| 工具 | 可以做什么 |
| --- | --- |
| [**工作模式与音量**](docs/audio-and-work-mode.md) | 进入专注模式，切换音频设备，[调整设备支持的音量选项](docs/per-app-audio.md) |
| [**日历**](docs/calendar.md) | 用倒计时或秒表，记录日程并设置提醒 |
| [**电源、存储与活动监视器**](docs/storage-and-activity.md) | 查看充电状态、磁盘空间、CPU、RAM 和运行中的应用 |

<img src="docs/media/readme/panels/sub-endfield.zh-cn.png" alt="终末地" width="100%">

| 工具 | 可以做什么 |
| --- | --- |
| [**地图**](docs/map.md) | 探索离线地形图，添加并自定义标记 |
| [**可露希尔的小游戏**](docs/orbipom-runtime.md) | 玩融合！山团团！ |
| [**事件日志**](docs/event-log.md) | 像真正的管理员一样查看事件日志 |
| [**个人名片**](docs/personal-profile.md) | 自定义名片，自由编辑个人资料 |
| [**账号绑定**](docs/account-linking.md) | 绑定鹰角游戏账号，同步资料和理智倒计时 |

<sub>※ 账号绑定可选</sub>

![融合！山团团！演示](docs/media/readme/minigame.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<img src="docs/media/readme/panels/sub-settings.zh-cn.png" alt="设置与隐私" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-theme.zh-cn.png" alt="主题" width="112"></td>
<td>在<a href="docs/settings.md"><b>设置</b></a>里可以改主题、倾斜、时钟、图标和动画设置</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-language.zh-cn.png" alt="语言" width="112"></td>
<td>HUD 支持英语、简体中文、繁体中文、日语和韩语</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-privacy.zh-cn.png" alt="隐私" width="112"></td>
<td>便笺和设置都留在你的 Mac 上。绑定后的社区凭据保存在 macOS 钥匙串里。更新来自 GitHub；菜单栏和<b>关于</b>里都有更新选项</td>
</tr>
</table>

<br>

<img src="docs/media/readme/panels/section-04-credits.zh-cn.png" alt="//鸣谢" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-made-by.zh-cn.png" alt="制作" width="112"></td>
<td><a href="https://github.com/canyueY">胃疾癣</a></td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-inspired-by.zh-cn.png" alt="灵感来源" width="112"></td>
<td>《明日方舟：终末地》、<a href="https://github.com/QinAnze/zmd-charge">QinAnze</a> 和 <a href="https://www.bilibili.com/video/BV1DBaP6yEHs/">llynxxx</a></td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-license.zh-cn.png" alt="许可证" width="112"></td>
<td>原创代码采用 <a href="LICENSE">MIT 许可证</a>，第三方素材和库保留各自的许可条款。<a href="CREDITS.md">完整鸣谢</a></td>
</tr>
</table>

<sub>※ 这是一个非官方同人项目。游戏素材和品牌标识归鹰角网络及各自的权利人所有</sub>

<br>

<img src="docs/media/readme/panels/signoff.png" alt="END OF TRANSMISSION. SEE YOU ON TALOS-II, ENDMINISTRATOR." width="100%">

<a href="https://github.com/canyueY/EndfieldHUD/issues"><img src="docs/media/readme/panels/footer.zh-cn.png" alt="[ 反馈问题 ]" width="100%"></a>
