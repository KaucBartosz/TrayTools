# TrayMediaControl

[TrayTools](../README.md) · [Latest release](https://github.com/KaucBartosz/TrayTools/releases/latest)

Play or pause media and adjust the player's volume from the Windows notification area. Run [TrayMediaControl.exe](TrayMediaControl.exe) on Windows 10 or 11 x64, or select TrayMediaControl in the [TrayTools installer](../Installer/README.md).

## First use

Start a song or video in your usual player. Look near the clock or open the tray overflow. The icon shows **what the next click will do**. While music is playing, click the blue bars to pause. Click the green triangle to resume.

![The tray icon changes from Play to Pause when playback starts and back to Play when paused](docs/playback.gif)

| Gesture | Action |
| --- | --- |
| Left-click | Play or pause the media session selected by Windows |
| Hover | Check the available action or see whether a session is available |
| Right-click | Open volume and startup settings or exit |
| Mouse wheel | Change the player's volume when wheel control is enabled |

Session tracking requires Windows 10 version 1809 or later and a compatible player. If the tooltip shows **Media key** or **No active media session**, a click sends the system play/pause key. The player decides whether to respond.

## Adjust the player's volume

1. Right-click the icon and enable **Adjust volume with the mouse wheel**. It starts off.
2. Choose **Volume step** to set the change per notch from 1 to 10 percentage points. The default is 2.
3. Scroll up or down over the icon. Each full notch counts, including during rapid scrolling. Volume stays between 0% and 100%.

![Two upward notches at the default step raise app volume from 40% to 42% and then 44%](docs/volume.gif)

Check the app in **Windows Volume Mixer** to see the change. The master volume and the slider on a web page stay where they were. Browser tabs may share the same mixer session.

If the tooltip shows **No matching audio session**, TrayMediaControl could not identify a single audio session for the selected player. It leaves volume unchanged. Try playing audio in just one app and check the tooltip again.

## Startup and settings

Right-click **Start with Windows** to toggle automatic startup. Turn it off before moving a portable copy. **Exit** closes TrayMediaControl. Wheel settings are saved per user under `HKCU\Software\TrayTools\TrayMediaControl`.

## Build and test

Close TrayMediaControl and run these commands from the repository root with MinGW-w64 UCRT64 on PATH.

```powershell
.\TrayMediaControl\build.cmd
.\TrayMediaControl\test.cmd
```
