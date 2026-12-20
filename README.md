# TrayTools 🧰

Six small, independent utilities for the Windows system tray. Switch audio outputs, pause a video, restore a projector display, check network quality, highlight your pointer, or open a shortcut.

Run individual executables directly or use the [optional Windows installer](Installer/README.md). Select the tools you want and open [TrayTools Manager](TrayToolsManager/README.md) from Start to launch them or enable **Start with Windows**. The manager can be closed at any time. No background service is required.

## See TrayTools in action

[![TrayTools in action. Switch outputs, pause music, scroll for volume, check traffic and highlight the cursor. Open the MP4 with sound.](X-Graphics/TrayTools-demo.gif)](https://raw.githubusercontent.com/KaucBartosz/TrayTools/master/X-Graphics/TrayTools-demo.mp4)

[▶ Watch with sound · 15 seconds (MP4)](https://raw.githubusercontent.com/KaucBartosz/TrayTools/master/X-Graphics/TrayTools-demo.mp4)

<details>
<summary>Video player</summary>

<video controls playsinline preload="none" width="800" poster="X-Graphics/1-TrayTools.png" src="https://raw.githubusercontent.com/KaucBartosz/TrayTools/master/X-Graphics/TrayTools-demo.mp4"></video>

[Open the video file in this repository](X-Graphics/TrayTools-demo.mp4)

</details>

| TrayTools overview | Audio and media controls |
| --- | --- |
| [![Six Windows utilities in one tray panel](X-Graphics/1-TrayTools.png)](X-Graphics/1-TrayTools.png) | [![Switch between headphones and speakers and control playback](X-Graphics/2-Audio.png)](X-Graphics/2-Audio.png) |
| **Network traffic** | **Shortcut drawers** |
| [![TrayNetwork graph showing 60 seconds of downloads and uploads](X-Graphics/3-Network.png)](X-Graphics/3-Network.png) | [![TrayShortcut drawer with colorful pixel art icons](X-Graphics/4-Shortcuts.png)](X-Graphics/4-Shortcuts.png) |

## Mouse controls

| Tool | Left-click | Right-click |
| --- | --- | --- |
| [TrayAudio](TrayAudio/README.md) | Switch outputs or cycle favorites | Configure profiles, tray mode and volume controls |
| [TrayMediaControl](TrayMediaControl/README.md) | Play or pause the current media session | Set the mouse wheel volume step |
| [TrayProjector](TrayProjector/README.md) | Duplicate or extend the desktop | Choose a display mode or enable automatic recovery |
| [TrayNetwork](TrayNetwork/README.md) | Open a live traffic graph and connection statistics | Configure monitoring, icons, and notifications |
| [TrayPointer](TrayPointer/README.md) | Toggle Halo, Laser dot, or Circle | Find the cursor and configure shake detection, cursor growth, and click indicators |
| [TrayShortcut](TrayShortcut/README.md) | Open a shortcut or expand a drawer | Organize drawers, customize shortcuts and import or export layouts |

**Building a new tool?** Keep the main action one click away and let the process sleep whenever it can. See the [TrayTools design philosophy](PHILOSOPHY.md) for shared conventions, resource targets, and release checks.

## Getting started

For Windows 10 and 11 x64, [download the latest MSI](https://github.com/KaucBartosz/TrayTools/releases/latest), select the tools you want and open [TrayTools Manager](TrayToolsManager/README.md) from Start. If you previously used portable copies, disable their startup entries first to avoid conflicts.

1. For portable use, download the repository or [build from source](#building-from-source).
2. Open the folder for the utility you want and run the executable with the same name, such as [TrayMediaControl.exe](TrayMediaControl/TrayMediaControl.exe).
3. Look for its icon near the clock. If Windows hides it, open the tray overflow menu. Right-click the icon for settings or **Exit**.

**Start with Windows** is optional for each tool. TrayAudio, TrayMediaControl, TrayProjector, TrayPointer and TrayShortcut use individual shortcuts in your Startup folder. TrayNetwork uses the current user's registry Run key. Turn startup off before moving an executable, then enable it again from the new location.

## TrayShortcut

[TrayShortcut 1.7](TrayShortcut/README.md) organizes shortcuts in searchable, pinnable drawers. Right-click a drawer and choose **TrayTools → Add TrayTools action** to control an updated utility that is already running. **Find TrayTools shortcuts** adds shortcuts for starting the tools. Choose **TrayTools → Create or refresh TrayTools drawer** for live tiles and optional native icon hiding. Any subset works, including TrayShortcut alone or with just TrayAudio and TrayMediaControl. The shared [TrayActions.h](TrayActions.h) and [TrayBridge.h](TrayBridge.h) headers are needed at build time only.

## TrayAudio

[TrayAudio](TrayAudio/README.md) switches Windows playback outputs from the notification area. Click a device icon to use it, choose a single icon with a list, or cycle favorite outputs with **Quick switch**. Middle-click to mute and enable the mouse wheel to adjust volume on any output.

Right-click **Profiles and favorites** to name devices, set activation volume and limits, or switch automatically when headphones connect. [See controls, priorities and setup examples](TrayAudio/README.md#first-use).

## TrayMediaControl

The icon shows the action available on click. A green triangle plays or resumes media. Blue bars pause it. The tool follows the media session selected by Windows. If no session is available, clicking sends the system play/pause key. Session tracking requires Windows 10 version 1809 or later and a compatible player.

Enable **Adjust volume with the mouse wheel** and scroll over the icon. **Volume step** sets the change per notch from 1 to 10 percentage points, with a default of 2. Every full notch counts, even during rapid scrolling. Volume stays between 0% and 100%.

Volume changes apply to the player's session in Windows Volume Mixer. Browser tabs may share that session. The page's own player slider stays unchanged. If the tool cannot identify a single matching audio session, it leaves the volume alone.

## TrayProjector

Choose **Duplicate** or **Extend** as the default left-click action. Use **Duplicate now** or **Extend now** for a one-time change. These commands affect the Windows desktop layout across displays.

- **Apply when a display connects** reacts to any newly connected external display, including a regular monitor.
- **Keep laptop display duplicated** restores mirroring if Windows drops it while a projector is still connected. It checks at startup, after wake and display changes, and once a minute. It attempts recovery twice per incident, at least 30 seconds apart.

Both options start disabled. Enabling one turns off the other.

> [!WARNING]
> Automatic recovery can put your desktop back on the projector after you use **Win+P**. Turn recovery off before showing private content. Selecting **Extend** or **Extend now** in TrayProjector also turns recovery off.

## TrayNetwork

Hover over the icon for traffic rates, local IP, latency, jitter, and packet loss. Left-click for a 60-second graph or middle-click to copy the local IP address.

**Eco** reads interface counters every 5 seconds and pings Cloudflare every 15 seconds by default. If the primary target fails, it checks Google as a backup. **Ultra Eco** sends no pings and stops periodic sampling while the panel is closed.

See the [TrayNetwork guide](TrayNetwork/README.md) for status colors, network targets, portable settings, and polling intervals.

## Building from source

Use a Windows x64 MinGW-w64 toolchain with C++17 support. Put `g++` and `windres` on your PATH. Keep the repository layout intact so the compiler can find the shared headers.

Exit the tool you are rebuilding, then run its build script from the repository root in PowerShell.

```powershell
.\TrayAudio\build.cmd
.\TrayMediaControl\build.cmd
.\TrayProjector\build.cmd
.\TrayNetwork\build.cmd
.\TrayPointer\build.cmd
.\TrayShortcut\build.cmd
.\TrayToolsManager\build.cmd
```

Each script writes the executable into its own project folder. Only the matching C++ build is needed for normal use. The older TrayAudio binaries and C# source are legacy versions.

### Checks

- `TrayShortcut\test.cmd` checks targets, 48 shortcut icons, eight drawer icons, editor controls, migration and temporary registry settings. Add `preview` to exercise the drawer panel. Add `live` to **run temporary EXE, BAT and CMD probes**.

- `TrayPointer\test.cmd` checks gesture timing, growth, input registration and overlay handle counts without changing preferences.

- `TrayMediaControl\test.cmd` checks volume steps, saved settings, and access to the current media session without changing volume.
- `TrayProjector\test.cmd` checks display detection and requests validation of both layouts without applying them. A single-screen setup may reject both layouts.
- `TrayNetwork\test.cmd` checks configuration, startup registration in a test key, connection quality, and Ultra Eco. Add `live` for real network probes.
- `TrayAudio\test.cmd` checks icons, the profile editor, volume calculations, favorites, automatic selection and settings using a temporary registry key. It reads device levels without switching outputs or changing volume.
- `TrayAudio\test-clicks.ps1` **changes the active audio output** during the test. It requires the original device IDs, the running utility, and the legacy test helper.


### Inspired by ❤️ - https://github.com/krisgfx9/Wireless-Device-Battery-Monitor

## Code signing policy

Version 1.0.0 is unsigned. See the [Code signing policy](CODE_SIGNING.md) for the planned SignPath Foundation integration, project roles and verification process. The [privacy policy](PRIVACY.md) describes local settings and TrayNetwork's default network probes.
