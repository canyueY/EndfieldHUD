# EndfieldHUD

<a href="https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20"><img src="docs/media/readme/panels/hero.png" alt="EndfieldHUD" width="100%"></a>

<p align="center">
  <a href="https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20"><img src="docs/media/readme/panels/button-release.png" alt="Latest release v1.3.1" height="36"></a>
  <a href="LICENSE"><img src="docs/media/readme/panels/button-license.png" alt="License: MIT" height="36"></a>
  <a href="https://github.com/canyueY/EndfieldHUD/issues"><img src="docs/media/readme/panels/button-feedback.png" alt="Report bugs or give suggestions" height="36"></a>
</p>

<p align="center">
  <a href="README.md"><img src="docs/media/readme/panels/lang-en-active.png" alt="English" height="36"></a>
  <a href="README.zh-CN.md"><img src="docs/media/readme/panels/lang-zh-cn.png" alt="简体中文" height="36"></a>
  <a href="README.zh-TW.md"><img src="docs/media/readme/panels/lang-zh-tw.png" alt="繁體中文" height="36"></a>
  <a href="README.ja.md"><img src="docs/media/readme/panels/lang-ja.png" alt="日本語" height="36"></a>
  <a href="README.ko.md"><img src="docs/media/readme/panels/lang-ko.png" alt="한국어" height="36"></a>
</p>

EndfieldHUD brings an *Arknights: Endfield*–inspired overlay to the desktop. The Windows Start Menu Edition puts a searchable launcher on the left and everyday tools like notes, files, music, and system status on the right.

- **Home Search** finds installed apps, indexed local files, Windows settings, HUD modules, and tasks. It supports pinyin initials and quick calculations.
- **Tasks** lets you set priorities and reminders, export an `.ics` file for Windows Calendar, and schedule Windows notifications with the installed edition.
- **Clash** displays proxy groups, rules, connections, and logs when a compatible controller is connected.
- **Interface languages** include English, Simplified Chinese, Traditional Chinese, Japanese, and Korean.

<a name="installation"></a>

## Install on Windows

Build 20 is available for **Windows 11 x64**. Run the installer, or extract the portable ZIP and open `EndfieldHUD.exe`. Open the HUD from the system tray or press <kbd>Ctrl</kbd> + <kbd>`</kbd>. You can change the shortcut in Hotkeys.

[Installer (EXE)](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-setup.exe) · [Portable (ZIP)](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-portable.zip) · [SHA-256 checksums](https://github.com/canyueY/EndfieldHUD/releases/download/v1.3.1-build20/EndfieldHUD-1.3.1-build20-windows-x64-SHA256SUMS.txt) · [Release notes](https://github.com/canyueY/EndfieldHUD/releases/tag/v1.3.1-build20)

The repository also includes the [macOS implementation](Sources). This release publishes Windows packages only.

<img src="docs/media/readme/panels/sub-linux.png" alt="Linux: Hyprland / Community port" width="100%">

<a href="https://github.com/OctoberPrayRain/HyprEndfield"><img src="docs/media/readme/panels/banner-linux.png" alt="Linux: HyprEndfield for Hyprland" width="100%"></a>

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-download.png" alt="Download" width="112"></td>
<td><a href="https://github.com/OctoberPrayRain/HyprEndfield"><b>HyprEndfield</b></a> by <a href="https://github.com/OctoberPrayRain">OctoberPrayRain</a></td>
</tr>
</table>

> [!WARNING]
> HyprEndfield is a community port made by OctoberPrayRain, not by me. Use it at your own risk. I'm not responsible for any loss it causes.

<br>

<img src="docs/media/readme/panels/sub-using.png" alt="Using the HUD" width="100%">

![HUD opening and closing](docs/media/readme/opening.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-controls.png" alt="Controls" width="112"></td>
<td>Use the side buttons to switch sections, and scroll the right side for more. <b>Esc</b> backs out of an edit before closing the HUD. Closing it keeps the app running; the red power button quits the app.</td>
</tr>
</table>

<br>

<img src="docs/media/readme/panels/section-02-require.png" alt="//REQUIREMENTS" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-mac.png" alt="Mac" width="112"></td>
<td>Apple silicon: <b>macOS 11+</b>. Intel: <b>macOS 10.15.4+</b>. Some tools need a newer system or supported hardware.</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-windows.png" alt="Windows" width="112"></td>
<td><b>Windows 11, 64-bit (x64)</b>. Windows 10 and ARM64 aren't supported. It needs a Direct3D 11 graphics card and about 64 MiB of disk space.</td>
</tr>
</table>

<img src="docs/media/readme/panels/sub-permissions.png" alt="Permissions: asked only when needed" width="100%">

Allow permissions when you use the features that need them:

| Permission | Used for |
| --- | --- |
| **Accessibility** | Letting Work Mode switch macOS Focus through Control Center. The timer works without it. |
| **System Audio Recording** | Experimental per-app volume on macOS 14.2+. Audio isn't saved. |
| **Automation** | Controlling supported music apps when macOS asks. |
| **Notifications** | Update alerts and calendar reminders. |
| **Files and folders** | Opening the files, pictures, and videos you choose. |

> [!TIP]
> You can review permissions in **System Settings → Privacy & Security**; notifications have their own settings page.

<br>

<img src="docs/media/readme/panels/section-03-functions.png" alt="//FUNCTIONS" width="100%">

![Switching HUD sections](docs/media/readme/modules.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<img src="docs/media/readme/panels/sub-desk.png" alt="Desk Tools" width="100%">

| Tool | What you can do |
| --- | --- |
| [**Notes**](docs/notes-canvas.md) | Write, draw, make checklists, and add images or videos. Pin panels across sections. |
| [**Temporary File Shelf**](docs/file-shelf.md) | Drop files in, preview them, and drag them back out. Originals stay where they are. |
| [**Clipboard Cache**](docs/clipboard-cache.md) | Scroll through recent copied text, links, images, and files. History clears when you quit. |
| [**Archive**](docs/archive.md) | Keep documents in your own categories, with rich text and media. |
| [**App shortcuts**](docs/app-shortcuts.md) | Add your apps with custom names and icons. |

<img src="docs/media/readme/panels/sub-media.png" alt="Media" width="100%">

| Tool | What you can do |
| --- | --- |
| [**E-Reader**](docs/reader.md) | Read novels and PDFs, bookmark pages, and zoom in. |
| [**Media Assembly**](docs/media-assembly.md) | Edit pictures and videos with cropping, adjustments, filters, and stickers. |
| [**Projection**](docs/projection.md) | Draw on a screen-sized canvas, with an optional dotted background. |
| [**Now Playing**](docs/now-playing.md) | See album art and available lyrics, and control playback. |

<img src="docs/media/readme/panels/sub-system.png" alt="System" width="100%">

| Tool | What you can do |
| --- | --- |
| [**Work Mode & Volume**](docs/audio-and-work-mode.md) | Enter Focus mode, switch audio devices, and [adjust supported volume controls](docs/per-app-audio.md). |
| [**Calendar**](docs/calendar.md) | Run a timer or stopwatch, and keep events with reminders. |
| [**Battery, Storage & Activity Monitor**](docs/storage-and-activity.md) | Check charging status, disk space, CPU, RAM, and running apps. |

<img src="docs/media/readme/panels/sub-endfield.png" alt="Endfield" width="100%">

| Tool | What you can do |
| --- | --- |
| [**Map**](docs/map.md) | Explore the offline terrain map and place and customize pins. |
| [**Closure's Minigame**](docs/orbipom-runtime.md) | Play OrbiPom! MERGE! |
| [**Event Log**](docs/event-log.md) | Check the event log like a real Endministrator. |
| [**Personal ID**](docs/personal-profile.md) | Customize your card. You can edit profile data freely. |
| [**Account Binding**](docs/account-linking.md) | Link a HYPERGRYPH game account for profile data and sanity countdowns. |

<sub>※ Linking is optional.</sub>

![OrbiPom! MERGE! gameplay](docs/media/readme/minigame.gif)

<img src="docs/media/readme/panels/divider.png" alt="" width="100%">

<img src="docs/media/readme/panels/sub-settings.png" alt="Settings &amp; Privacy" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-theme.png" alt="Theme" width="112"></td>
<td>In <a href="docs/settings.md"><b>Settings</b></a>, change the theme, tilt, clock, icons, and animation settings.</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-language.png" alt="Language" width="112"></td>
<td>The HUD supports English, Simplified Chinese, Traditional Chinese, Japanese, and Korean.</td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-privacy.png" alt="Privacy" width="112"></td>
<td>Your notes and settings stay on your Mac. Linked community credentials use macOS Keychain. Updates come from GitHub; check the menu bar or <b>About</b> for update controls.</td>
</tr>
</table>

<br>

<img src="docs/media/readme/panels/section-04-credits.png" alt="//CREDITS" width="100%">

<table>
<tr>
<td width="120"><img src="docs/media/readme/panels/chip-made-by.png" alt="Made by" width="112"></td>
<td><a href="https://github.com/canyueY">胃疾癣</a></td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-inspired-by.png" alt="Inspired by" width="112"></td>
<td><i>Arknights: Endfield</i>, <a href="https://github.com/QinAnze/zmd-charge">QinAnze</a>, and <a href="https://www.bilibili.com/video/BV1DBaP6yEHs/">llynxxx</a></td>
</tr>
<tr>
<td><img src="docs/media/readme/panels/chip-license.png" alt="License" width="112"></td>
<td>Original code is <a href="LICENSE">MIT licensed</a>; third-party assets and libraries keep their own terms. <a href="CREDITS.md">Full credits</a></td>
</tr>
</table>

<sub>※ An unofficial fan project. Game artwork and branding belong to HYPERGRYPH and their respective owners.</sub>

<br>

<img src="docs/media/readme/panels/signoff.png" alt="END OF TRANSMISSION. SEE YOU ON TALOS-II, ENDMINISTRATOR." width="100%">

<a href="https://github.com/canyueY/EndfieldHUD/issues"><img src="docs/media/readme/panels/footer.png" alt="[ REPORT A BUG ]" width="100%"></a>
