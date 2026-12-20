# TrayAudio

[TrayTools](../README.md) · [Latest release](https://github.com/KaucBartosz/TrayTools/releases/latest)

Switch between headphones, speakers and HDMI displays from the Windows notification area. Run [TrayAudio.exe](TrayAudio.exe) on Windows 10 or 11 x64, or select TrayAudio in the [TrayTools installer](../Installer/README.md).

## First use

Look near the clock or open the tray overflow. By default, each connected playback device gets an icon. Click one to set the Windows console and multimedia outputs. The communications output stays separate unless you opt in.

The active output is mint green. Other outputs are gray. A red slash means muted and a blue dot identifies the communications output. Hover over an icon for its name, volume and status.

| Gesture | Action |
| --- | --- |
| Left-click | Switch outputs according to the current tray mode |
| Right-click | Open the device and application settings |
| Middle-click | Toggle mute on this output |
| Mouse wheel | Adjust this output by two percentage points per step when enabled |
| Shift + left-click | Set the communications output only |
| Ctrl + left-click | Play a short test tone on this output without switching |

Mute and volume controls work on inactive devices too. Enable **Adjust volume with the mouse wheel** in the right-click menu. The test tone uses the current level and respects mute.

![Enabling Adjust volume with the mouse wheel and reopening the menu to confirm the check mark](docs/mouse-wheel.gif)

## Switch between two favorites

1. Right-click any icon and open **Profiles and favorites**.
2. Select your headphones, check **Favorite for Quick switch** and save. Repeat for your speakers.
3. Choose **Tray mode → Quick switch**. Click the single icon to alternate between the two outputs.

![Selecting Quick switch in the Tray mode submenu and reopening it to verify the selected mode](docs/quick-switch.gif)

Quick switch skips disconnected devices. If there is no other connected favorite, it opens the device list. **Single icon** always opens the list. **Multiple icons** restores separate icons and their saved visibility.

Use **Switch output** to select a hidden device. In Multiple icons mode, **Show devices in tray** changes visibility. If all devices are hidden or disconnected, a fallback icon keeps settings accessible.

## Device profiles

Open **Device profile and name** on an icon or choose an entry under **Profiles and favorites**. A check mark in that list identifies a favorite.

In this example, **Desk headphones** is a Quick switch favorite with priority 1. Connecting the headphones selects them automatically at 25% volume. The profile caps wheel adjustments at 40%.

![Creating the Desk headphones profile, enabling automatic switching and entering activation and maximum volumes](docs/device-profile.gif)

- **Display name** changes the local label. Clear it to use the Windows name. **Device icon** offers 11 designs.
- **Switch on connection** lets a newly connected device take over. Set priority from 1 (highest) to 99 (lowest). If two automatic devices connect together, the lower number wins. An equal or lower priority cannot displace the current automatic output through this rule.
- **Restore previous output on disconnect** returns to the preceding connected output after an automatic switch. If that output is unavailable, another automatic device may take over. Manual choices survive ordinary rescans. Windows can also change defaults independently.
- **On activation** sets a volume each time TrayAudio selects the output. **Maximum** caps activation and wheel adjustments. Both accept 0–100. Leave either blank to disable it. TrayAudio cancels switching if it cannot apply the configured volume. Other apps and Windows can still exceed the maximum.
- Enable **Also use for communications on activation** to move calls with playback. Enable **Play confirmation tone on activation** for audible feedback.

## Startup and troubleshooting

Right-click and choose **Start with Windows** to launch automatically. Turn it off before moving the executable. **Exit** closes TrayAudio.

Settings are stored per user under `HKCU\Software\TrayTools\TrayAudio\Outputs`. Reinstalling a driver may assign a new endpoint ID. If an app keeps playing on the old device, check whether it has an explicit output selected. Switching relies on the undocumented Windows IPolicyConfig interface, so compatibility can vary.

## Build and test

From the repository root with MinGW-w64 UCRT64 on PATH, close TrayAudio and run the following in PowerShell.

```powershell
.\TrayAudio\build.cmd
.\TrayAudio\test.cmd
```

The test uses a temporary registry key, reads endpoint levels and checks icons, profiles, volume calculations and selection rules. It leaves audio routing unchanged. The separate legacy `test-clicks.ps1` changes the default output and depends on specific device IDs.
