# EndfieldHUD

<a href="https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20"><img src="docs/media/readme/panels/hero.zh-tw.png" alt="EndfieldHUD" width="100%"></a>

<p align="center">
  <a href="https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20"><img src="docs/media/readme/panels/button-release.png" alt="最新版本 v1.3.1" height="36"></a>
  <a href="LICENSE"><img src="docs/media/readme/panels/button-license.png" alt="授權：MIT" height="36"></a>
  <a href="https://github.com/canyueY/EndfieldHUD/issues"><img src="docs/media/readme/panels/button-feedback.zh-tw.png" alt="回報問題或提出建議" height="36"></a>
</p>

<p align="center">
  <a href="README.md"><img src="docs/media/readme/panels/lang-en.png" alt="English" height="36"></a>
  <a href="README.zh-CN.md"><img src="docs/media/readme/panels/lang-zh-cn.png" alt="简体中文" height="36"></a>
  <a href="README.zh-TW.md"><img src="docs/media/readme/panels/lang-zh-tw-active.png" alt="繁體中文" height="36"></a>
  <a href="README.ja.md"><img src="docs/media/readme/panels/lang-ja.png" alt="日本語" height="36"></a>
  <a href="README.ko.md"><img src="docs/media/readme/panels/lang-ko.png" alt="한국어" height="36"></a>
</p>

EndfieldHUD 是一款受《明日方舟：終末地》啟發的桌面 HUD。Windows 開始功能表版左側是應用程式啟動器與搜尋，右側可開啟便箋、檔案架、音樂和系統狀態等工具。

- **首頁搜尋**支援已安裝的應用程式、已建立索引的本機檔案、Windows 設定、HUD 模組和待辦，也支援拼音首字母和快速計算。
- **待辦**可設定優先順序和提醒，匯出 `.ics` 後可在 Windows 行事曆匯入。安裝版支援 Windows 系統通知。
- **Clash 面板**連線至相容控制器後，可切換代理節點並查看規則、連線和記錄。
- **介面語言**支援繁體中文、简体中文、English、日本語和 한국어。

<a name="installation"></a>

## 安裝 Windows 版

Build 20 適用於 **Windows 11 x64**。執行安裝程式，或解壓縮可攜版後執行 `EndfieldHUD.exe`。從系統匣或按 <kbd>Ctrl</kbd> + <kbd>`</kbd> 開啟 HUD，快速鍵可在應用程式內變更。

[安裝程式（EXE）](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-setup.exe) · [可攜版（ZIP）](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-portable.zip) · [SHA-256 校驗檔](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-SHA256SUMS.txt) · [版本說明](https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20)

儲存庫同時保留 [macOS 版原始碼](Sources)。本次發行提供 Windows 版本的安裝程式和可攜版。

<img src="docs/media/readme/panels/sub-linux.zh-tw.png" alt="Linux：Hyprland / 社群移植版" width="100%">

<a href="https://github.com/OctoberPrayRain/HyprEndfield"><img src="docs/media/readme/panels/banner-linux.png" alt="Linux：適用於 Hyprland 的 HyprEndfield" width="100%"></a>

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-download.zh-tw.png" alt="下載" width="112"></td>
<td><a href="https://github.com/OctoberPrayRain/HyprEndfield"><b>HyprEndfield</b></a>（作者：<a href="https://github.com/OctoberPrayRain">OctoberPrayRain</a>）</td>
</tr>
</table>

> [!WARNING]
> HyprEndfield 是 OctoberPrayRain 製作的社群移植版，不是我製作的。請自行承擔使用風險，因使用它造成的任何損失我概不負責

<br>

<img src="docs/media/readme/panels/sub-using.zh-tw.png" alt="使用 HUD" width="100%">

![HUD 展開與收起](docs/media/readme/opening.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-controls.zh-tw.png" alt="操作" width="112"></td>
<td>用兩側按鈕切換功能，右側可捲動。<b>Esc</b> 會先離開編輯，再關閉 HUD。關閉 HUD 後 App 仍會執行；點選紅色電源按鈕或在選單列的圖示上按右鍵可以結束 App</td>
</tr>
</table>

<br>

<img src="docs/media/readme/panels/section-02-require.zh-tw.png" alt="//系統需求" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-mac.zh-tw.png" alt="Mac" width="112"></td>
<td>蘋果 M 系列晶片：<b>macOS 11+</b>。Intel：<b>macOS 10.15.4+</b>。部分功能需要較新的系統或支援的硬體</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-windows.zh-tw.png" alt="Windows" width="112"></td>
<td><b>Windows 11 64 位元（x64）</b>，不支援 Windows 10 和 ARM64。需要支援 Direct3D 11 的顯示卡，以及大約 64 MiB 磁碟空間</td>
</tr>
</table>

<img src="docs/media/readme/panels/sub-permissions.zh-tw.png" alt="權限：用到時再允許" width="100%">

用到相關功能時，再允許它需要的權限：

| 權限 | 用來做什麼 |
| --- | --- |
| **輔助使用** | 讓工作模式透過控制中心切換 macOS 專注模式。不授權也能用計時器 |
| **系統音訊錄製** | macOS 14.2+ 的實驗性個別 App 音量控制。不會儲存音訊 |
| **自動化** | 在 macOS 提示時，允許控制支援的音樂 App |
| **通知** | 更新提醒和日曆提醒 |
| **檔案與檔案夾** | 開啟你選擇的檔案、圖片和影片 |

> [!TIP]
> 權限可以在**系統設定 → 隱私權與安全性**裡查看；通知有獨立的設定頁面

<br>

<img src="docs/media/readme/panels/section-03-functions.zh-tw.png" alt="//功能" width="100%">

![切換 HUD 功能](docs/media/readme/modules.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<img src="docs/media/readme/panels/sub-desk.zh-tw.png" alt="桌面工具" width="100%">

| 工具 | 可以做什麼 |
| --- | --- |
| [**便箋**](docs/notes-canvas.md) | 寫字、畫畫、待辦清單，還能加入圖片或影片。釘選面板後切換到別的模組不會消失 |
| [**檔案暫存架**](docs/file-shelf.md) | 拖入、預覽檔案，還能再拖出來。原始檔案保留在原本的位置 |
| [**剪貼簿**](docs/clipboard-cache.md) | 捲動查看最近複製的文字、連結、圖片和檔案。結束 App 後清空記錄 |
| [**檔案庫**](docs/archive.md) | 按自己的分類儲存文件，支援格式化文字和圖片、影片 |
| [**App 捷徑**](docs/app-shortcuts.md) | 加入自己的 App，自訂名稱和圖示 |

<img src="docs/media/readme/panels/sub-media.zh-tw.png" alt="影音閱讀" width="100%">

| 工具 | 可以做什麼 |
| --- | --- |
| [**閱讀器**](docs/reader.md) | 看小說和 PDF，加書籤，放大頁面 |
| [**影像加工**](docs/media-assembly.md) | 裁切、調整圖片和影片，加入濾鏡和貼紙 |
| [**投影**](docs/projection.md) | 在全螢幕畫布上畫畫，也可以開啟點陣背景 |
| [**目前播放**](docs/now-playing.md) | 看專輯封面和可用的歌詞，控制播放 |

<img src="docs/media/readme/panels/sub-system.zh-tw.png" alt="系統" width="100%">

| 工具 | 可以做什麼 |
| --- | --- |
| [**工作模式與音量**](docs/audio-and-work-mode.md) | 進入專注模式，切換音訊裝置，[調整裝置支援的音量選項](docs/per-app-audio.md) |
| [**日曆**](docs/calendar.md) | 用倒數計時或碼錶，記錄行程並設定提醒 |
| [**電源、儲存與活動監視器**](docs/storage-and-activity.md) | 查看充電狀態、磁碟空間、CPU、RAM 和執行中的 App |

<img src="docs/media/readme/panels/sub-endfield.zh-tw.png" alt="終末地" width="100%">

| 工具 | 可以做什麼 |
| --- | --- |
| [**地圖**](docs/map.md) | 探索離線地形圖，加入並自訂標記 |
| [**可露希爾的小遊戲**](docs/orbipom-runtime.md) | 玩融合！山團團！ |
| [**事件記錄**](docs/event-log.md) | 像真正的管理員一樣查看事件記錄 |
| [**個人名片**](docs/personal-profile.md) | 自訂名片，自由編輯個人資料 |
| [**帳號綁定**](docs/account-linking.md) | 綁定鷹角遊戲帳號，同步資料和理智倒數 |

<sub>※ 帳號綁定可選</sub>

![融合！山團團！示範](docs/media/readme/minigame.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<img src="docs/media/readme/panels/sub-settings.zh-tw.png" alt="設定與隱私" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-theme.zh-tw.png" alt="主題" width="112"></td>
<td>在<a href="docs/settings.md"><b>設定</b></a>裡可以改主題、傾斜、時鐘、圖示和動畫設定</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-language.zh-tw.png" alt="語言" width="112"></td>
<td>HUD 支援英語、簡體中文、繁體中文、日語和韓語</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-privacy.zh-tw.png" alt="隱私" width="112"></td>
<td>便箋和設定都留在你的 Mac 上。綁定後的社群憑證儲存在 macOS 鑰匙圈裡。更新來自 GitHub；選單列和<b>關於</b>裡都有更新選項</td>
</tr>
</table>

<br>

<img src="docs/media/readme/panels/section-04-credits.zh-tw.png" alt="//致謝" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-made-by.zh-tw.png" alt="製作" width="112"></td>
<td><a href="https://github.com/canyueY">胃疾癣</a></td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-inspired-by.zh-tw.png" alt="靈感來源" width="112"></td>
<td>《明日方舟：終末地》、<a href="https://github.com/QinAnze/zmd-charge">QinAnze</a> 和 <a href="https://www.bilibili.com/video/BV1DBaP6yEHs/">llynxxx</a></td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-license.zh-tw.png" alt="授權" width="112"></td>
<td>原創程式碼採用 <a href="LICENSE">MIT 授權</a>，第三方素材和函式庫保留各自的授權條款。<a href="CREDITS.md">完整致謝</a></td>
</tr>
</table>

<sub>※ 這是一個非官方同人專案。遊戲素材和品牌標誌歸鷹角網路及各自的權利人所有</sub>

<br>

<img src="docs/media/readme/panels/signoff.png" alt="END OF TRANSMISSION. SEE YOU ON TALOS-II, ENDMINISTRATOR." width="100%">

<a href="https://github.com/canyueY/EndfieldHUD/issues"><img src="docs/media/readme/panels/footer.zh-tw.png" alt="[ 回報問題 ]" width="100%"></a>
