# TrayProjector

[TrayTools](../README.md) · [Latest release](https://github.com/KaucBartosz/TrayTools/releases/latest)

Mirror your laptop on a projector or extend the desktop across monitors. Run [TrayProjector.exe](TrayProjector.exe) on Windows 10 or 11 x64, or select TrayProjector in the [TrayTools installer](../Installer/README.md).

## First use

Connect a second display. Find the icon near the clock or in the tray overflow. Hover to check the left-click action. It defaults to **Duplicate**.

| Right-click menu | What happens |
| --- | --- |
| **On left-click → Duplicate** | Future left-clicks show the same content on both screens |
| **On left-click → Extend** | Future left-clicks give you space to move windows between screens |
| **Duplicate now** | Mirror the desktop immediately and keep the saved left-click action |
| **Extend now** | Extend the desktop immediately and keep the saved left-click action |

Choosing a mode under **On left-click** saves it. Left-click the icon to apply it. For example, leave **Duplicate** selected and use **Extend now** while arranging windows. When ready, left-click once to show the same slides on both displays.

![Extend now separates the two screens, then a left-click restores the saved Duplicate layout](docs/modes.gif)

## Automatic switching

Both options start off. Enabling either one disables the other.

- **Apply when a display connects** applies your saved left-click action when a new external display appears. This includes ordinary monitors. Choose **Extend** before connecting a desk monitor if you want extra workspace.
- **Keep laptop display duplicated** sets the left-click action to **Duplicate** and tries to restore mirroring when the built-in and external displays are present but no longer mirrored.

> [!WARNING]
> Recovery can put private content back on the projector after you use **Win+P**. Turn it off before opening private windows. Choosing **Extend** or **Extend now** in the tray menu also turns recovery off.

![With recovery enabled, the projector returns to showing the laptop screen](docs/recovery.gif)

TrayProjector checks at startup, after wake and display changes, and once a minute while recovery is enabled. It tries twice per incident, at least 30 seconds apart.

## Startup and troubleshooting

Right-click **Start with Windows** to toggle automatic startup. Disable it before moving a portable copy. **Exit** stops monitoring. Settings are saved per user under `HKCU\Software\TrayTools\TrayProjector`.

If Windows rejects a switch, check the cable and confirm the second display appears in **Settings → System → Display**. Retry with **Duplicate now** or **Extend now** and note the Windows error code if it fails again.

## Build and test

Close TrayProjector and run these commands from the repository root with MinGW-w64 UCRT64 on PATH.

```powershell
.\TrayProjector\build.cmd
.\TrayProjector\test.cmd
```
