# TrayShortcut 1.7

[TrayTools](../README.md) · [Latest release](https://github.com/KaucBartosz/TrayTools/releases/latest)

Run [TrayShortcut.exe](TrayShortcut.exe) on Windows 10 or 11 x64. Keep frequently used shortcuts next to the clock and group the rest into drawers. Everything runs in one process.

## Shortcut drawers

Right-click a shortcut and choose **Move to drawer → Shortcut Drawer**. By default, hover over the new icon for 200 ms or click it to open the panel. A drawer only appears when it has visible shortcuts. Find empty drawers under **Drawers** on any tray icon.

[![Click the drawer icon and select a shortcut in the panel](docs/drawer.gif)](panel.png)

- Left-click a shortcut to open it. Right-click for its menu. Drag onto another tile to reorder. Scroll with the wheel when the grid exceeds the work area.
- Hover over a tile to see its name at the bottom. Press Esc, click outside or leave the panel and tray icon for 350 ms to dismiss it with the default settings.
- **Move to tray** removes one shortcut from its drawer. **Drawer shortcuts** toggles individual memberships. A shortcut belongs to at most one drawer.
- **Move all shortcuts to this drawer** collects shortcuts from the tray and other drawers. **Move contents to tray** empties the selected drawer. **Drawers → Move all shortcuts to tray** clears all assignments. Hidden items retain their visibility setting.
- Turn off **Enable shortcut drawers** to temporarily show the visible shortcuts separately. Turn it back on to restore their groups. Assigning a shortcut to a drawer enables drawers.
- Choose **Drawers → New drawer** to create another group. Use **Drawer appearance** to rename a drawer, pick one of eight designs and a color, configure 20/28/36 px icons, automatic or 4/6/8 columns, hover and labels. The panel adapts to available space. Removing a drawer returns its shortcuts to the tray.

![Drawer appearance and eight pixel icons](drawer.png)

### Timing, layout and search

- **Settings → Default drawer timing** sets open and close delays (0–60,000 ms), auto-close on pointer leave and close after launch. Select **Restore defaults** for 200 and 350 ms. Under **Drawer appearance → Timing**, save an override for a single drawer. Check **Use default timing** to follow the defaults again.
- Choose Grid, List or Compact, system/light/dark colors, spacing, title and alphabetical or manual order. Manual drag ordering is available with an empty search in manual order.
- Click the tray icon to focus the drawer. Type to filter names, optionally including paths. Arrow keys move the selection, Enter opens it and Esc clears the filter before closing. Hover alone keeps keyboard focus in your current app.
- **Pin** keeps a drawer open while launching shortcuts. Pin several drawers independently. Drag the left side of the footer to move a panel. Right-click its tray icon to set **Remember position**, **Lock position**, **Open pinned at startup** or **Reset position**. The saved position is relative to the monitor's work area. An unavailable display falls back to a visible work area.
- Choose **Sections and separators** to create, rename or remove headers and dividers. Right-click a tile and choose **Section** to move it. Click a named header to collapse or expand it. Search also finds collapsed entries. Removing a section keeps its shortcuts.
- **Shortcut interactions** assigns another shortcut to middle-click. Media tiles can also use play/pause, previous or next. Optional wheel adjustment over a media tile in a drawer uses the TrayMediaControl session and step setting. Other tiles keep normal scrolling.
- Drop files, folders, Windows shortcuts or browser links onto the open panel. Select the entries you want and confirm. No target runs during this step.

| List | Compact |
| --- | --- |
| ![List layout](list.png) | ![Compact layout](compact.png) |

## Optional integration in 1.7

TrayShortcut works alone. For a minimal audio setup, copy just TrayShortcut.exe, TrayAudio.exe and TrayMediaControl.exe into one trusted folder. Alternatively keep the original repository folders or select a trusted directory in **TrayTools → TrayTools Manager**. Running tools are also detected. Missing programs are not required. A saved integration can remain listed as missing until you remove it or reconnect the program.

1. Choose **TrayTools → Create or refresh TrayTools drawer**. Select the actions to add. Refresh adds missing actions to the generated drawer and keeps its existing customizations.
2. **Live TrayTools icon** shows current status for an action in a drawer or on the taskbar. Hover for details. Status depends on the running utility. Select a built-in icon or color to switch back to static artwork.
3. **Hide native tray icons** is opt-in. Turn it on separately for each tool or choose **Hide all integrated tools**. A visible action must remain in an enabled, registered drawer. Hiding covers that utility's tray icons, including additional audio and network indicators. It does not change the utility's saved preferences. Right-click a tile and select the tool's menu to reach native settings.
4. Choose **Restore all tray icons** to undo hiding. The tools also restore their own icons when drawers are disabled, the last relevant shortcut leaves the drawer, or TrayShortcut exits unexpectedly. A process wait handles unexpected exit without periodic polling.
5. The manager lists running, stopped, incompatible and missing tools. Use **Start**, **Native menu**, **Locate EXE** or **Refresh**. The default for stopped applications is a warning. Choose to ask first or start on demand. On-demand launch waits up to six seconds for readiness and sends a single action. Use trusted executable folders only.

| Audio and media only | All supported tools |
| --- | --- |
| ![Audio and media drawer](partial.png) | ![Full drawer](integrated.png) |

![Detected apps in the manager](manager.png)

## TrayTools actions

Right-click a shortcut or drawer and open **TrayTools**. **Find TrayTools shortcuts** searches the adjacent programs and standard repository folders. **Choose TrayTools folder** lets you select another location. These ordinary shortcuts start the selected executables.

**Add TrayTools action** creates a command for an already running, updated tool. Run the corresponding utility first or configure on-demand startup. A missing, older or unresponsive receiver produces a warning. Drawer links are internal and need a nonempty enabled destination.

| Receiver | Available commands |
| --- | --- |
| TrayAudio | Switch to a specific active playback endpoint |
| TrayMediaControl | Play/pause, previous track and next track |
| TrayProjector | Duplicate or extend displays |
| TrayNetwork | Show network panel or copy IP address |
| TrayPointer | Toggle halo or laser, find cursor |
| TrayShortcut | Open another drawer |

Actions can change the desktop, current audio output, clipboard or media playback. Each utility retains its settings and startup options. [TrayBridge.h](../TrayBridge.h) adds transient visibility, capabilities, native menus and status subscriptions. Each runs independently. [TrayActions.h](../TrayActions.h) defines a versioned Win32 WM_COPYDATA request with a fixed command number, a probe flag and an optional device identifier. No shell command is received through this interface. The protocol is local to the Windows desktop and does not authenticate callers. Run the utilities as a standard user.

## Launch groups and maintenance

- **Add launch group** selects existing shortcuts in the order shown. Choose a delay of 0–60,000 ms between launch requests. Windows determines when each app finishes starting. Groups cannot contain other groups. **Stop launch group** cancels remaining requests. Removing a shortcut unlinks it from groups.
- **Settings → Shortcut health check** runs on demand. It checks paths, duplicate targets, group membership, drawer links and action availability. Review an entry to edit, remove or ignore it for this scan. URL checks only validate syntax. Filesystem checks can access network shares.
- **Edit shortcut** and **Duplicate shortcut** open the relevant editor for an action or group. Use the context menu to change the icon, color or drawer.

## Create and edit shortcuts

1. Left-click the initial arrow with a plus, right-click a shortcut and choose **Add shortcut**, or choose **Add shortcut here** on a drawer.
2. Enter a full path or HTTP(S) URL. You can paste quoted paths, drop a file, or browse for files and folders. Variables such as `%USERPROFILE%\Downloads` expand at use time.
3. Choose a name and a location. Use one of 48 designs with a preset or custom color, the original Windows icon, or **Icon from file**. PNG, ICO and icons selected from EXE or DLL files are stored as 48 × 48 pixel copies. Original Windows icons are resolved from the target.
4. For EXE, BAT and CMD targets, use **Advanced** to set arguments, working directory, requested window state and optional administrator launch through Windows UAC. The default directory is the program's parent folder. Applications can override window state. **Test** runs the target immediately with these options. Only test trusted commands.
5. Choose **Save**. **Duplicate shortcut** opens an editable copy. **Remove shortcut** keeps the target intact.

![Shortcut editor](editor.png)

## Settings and backups

- **Visible shortcuts** controls visibility independently of membership. When no shortcuts are visible, the initial icon returns. Windows may put icons in its overflow area.
- **Settings → Middle-click action** defaults to showing a file in Explorer or copying a URL. Other choices are copy target, edit and none.
- **Settings → Export shortcuts** writes a local `.traylayout` file with shortcuts, embedded custom icons, launch options, drawers, ordering and middle-click settings. **Import shortcuts** previews targets, arguments, working directories and elevation requests. **Replace all** replaces the layout. Export a backup first. Import never launches the shortcuts. Only import trusted layouts.
- **Start with Windows** is optional and separate from the layout. It registers TrayShortcut in your Startup folder. **Exit** closes every TrayShortcut icon.

Settings are stored in the binary value `Layout17` under `HKCU\Software\TrayTools\TrayShortcut`. If absent, the app reads `Layout15`, `Layout13` or the original `Shortcuts` subkey. Older entries remain intact. Version 1.3 and 1.5 exports can be imported. Import resets native hiding, automatic tool launch and opening pinned drawers at startup. The machine-local tool folder is kept separately. The binary layout and exports are unencrypted. Avoid storing secrets. Layouts support up to 16 MiB, 1,000 drawers and 10,000 shortcuts, subject to Windows resource limits. No favicon downloads or background target polling. Windows may access remote locations while resolving network paths and icons.

## Build and verification

Run `build.cmd` with MinGW-w64 x64 g++ and windres on PATH. Close the utility before replacing its executable. Use `build.cmd stage` to compile TrayShortcut.next.exe while the current version runs.

- `test.cmd` uses temporary HKCU settings. It checks migration, layout encoding and validation, assignments, ordering, embedded images, editor controls, icon rendering and handle counts. Shell calls for folders, documents, websites and elevated launch are simulated.
- `test.cmd live` also **runs temporary EXE, BAT and CMD probes** in a directory with spaces.
- `test.cmd preview` briefly displays test windows and checks drawer rendering, filtering, pinning, group execution and mouse interactions. It writes BMP previews in this folder.
- `test.cmd probe` queries detected external commands without invoking them. Start the tools you want to probe before running the test.

A 30-second idle sample of v1.7 on Windows 11 build 26100 with a Ryzen 7 5800X with TrayAudio and TrayMediaControl running showed 1,941,504 private bytes and no measurable CPU time increase. This short sample does not establish zero CPU use. Manual checks remaining include mixed-DPI displays, Windows 10, Explorer restart, sleep/resume, UAC, startup and real file associations.
