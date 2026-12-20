# TrayTools Manager

[TrayTools](../README.md) · [Latest release](https://github.com/KaucBartosz/TrayTools/releases/latest)

Start individual TrayTools utilities and choose which ones launch when you sign in to Windows 10 or 11 x64. The [TrayTools installer](../Installer/README.md) includes the manager with every selection.

## First use

Open **TrayTools Manager** from Start or run [TrayToolsManager.exe](TrayToolsManager.exe) from this folder. On Polish Windows, use **Uruchom** for **Start**, **Uruchom z Windows** for **Start with Windows** and **Zamknij** for **Close**.

1. Find a tool marked **Stopped** and click **Start**.
2. Once it shows **Running**, look for its icon near the clock or in the tray overflow.
3. Choose **Close**. The manager exits and the tools keep running. To stop a tool, right-click its own tray icon and choose **Exit**.

![Starting TrayAudio changes its status to Running, then a separate checkbox enables automatic startup](docs/start.gif)

## Start with Windows

Check **Start with Windows** next to each tool you want at sign-in. Changes take effect immediately without a Save button. Checking the box leaves a stopped tool stopped until you launch it or sign in again. Clearing it lets a running tool finish the current session.

![Enabling and clearing Start with Windows while TrayAudio remains running](docs/startup.gif)

The manager can stay closed. [TrayNetwork](../TrayNetwork/README.md) uses the current user's registry Run key. [TrayAudio](../TrayAudio/README.md), [TrayMediaControl](../TrayMediaControl/README.md), [TrayPointer](../TrayPointer/README.md), [TrayProjector](../TrayProjector/README.md) and [TrayShortcut](../TrayShortcut/README.md) each use a shortcut in your Startup folder.

## Status and troubleshooting

| English | Polish | What to do |
| --- | --- | --- |
| Running | Działa | Use the tray icon. Start is disabled while the tool is running. |
| Stopped | Zatrzymany | Click Start to launch the tool now. |
| Not installed | Brak instalacji | Add the tool through the installer or check the portable folder layout. |
| Startup conflict | Konflikt autostartu | The startup checkbox is disabled. Check for an entry pointing to another copy. |

For portable use, keep the tool executables beside the manager or preserve the repository layout. When the manager runs from a folder named `TrayToolsManager`, it also looks in sibling folders such as `..\TrayAudio\TrayAudio.exe`.

Before switching from a portable copy to the MSI, disable **Start with Windows** in the old copy and exit it. Return to the manager window to refresh the startup settings, then enable startup for the installed copy.

## Build and test

Close the manager and run `.\TrayToolsManager\build.cmd` from the repository root with MinGW-w64 UCRT64 on PATH. The [installer test script](../Installer/test.ps1) builds and runs [the manager tests](Test.cpp) as part of its MSI checks.
