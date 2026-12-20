# TrayPointer

[TrayTools](../README.md) · [Latest release](https://github.com/KaucBartosz/TrayTools/releases/latest)

**Windows 10 and 11 x64.** Run [TrayPointer.exe](TrayPointer.exe) as a standard user. Look for the ring icon near the clock. All effects, the shortcut and automatic startup are off on first launch. Left-click for a halo or right-click and choose **Find cursor now** to try the locator once. Choose **Exit** to stop all effects.

TrayPointer helps you find the cursor on a large desktop and show an audience where to look. It runs from the notification area and follows the [TrayTools design philosophy](../PHILOSOPHY.md).

![Click the pointer icon to turn on the halo, move the cursor and click again to hide it](docs/halo.gif)

## Shake to find cursor

Right-click the tray icon and enable **Shake to find cursor**. Quickly move the pointer back and forth a few times. A high-contrast ring appears around the pointer on its current display, follows it briefly, then fades away. The gesture works even when continuous highlighting is off.

The locator never moves the pointer, changes its Windows size, or sends a click. It does not dim the presentation or take focus from the active window.

| Setting | Default | Behavior |
| --- | --- | --- |
| Shake to find cursor | Off | Enable gesture detection independently of presentation effects |
| Shake sensitivity | Medium | Low requires a more deliberate gesture. High accepts smaller movements. |
| Grow cursor while shaking | Off | Keep shaking after the ring appears to progressively enlarge the visible cursor up to 4×. |
| Locator duration | 1.5 s | Choose 1, 1.5, or 3 seconds, including the fade |
| Locator appearance | Mint with a dark outline | The ring is 8 DIP thick with a default outer diameter of 96 DIP. |
| Find cursor shortcut | Off | Optionally register Ctrl+Alt+P to find the cursor even when shake detection is off. |
| Reduced motion | Follow Windows | When Windows animations are disabled, show a fixed-size ring without growth, pulse, or fade. |

During a lecture, the pointer disappears against a detailed slide. Shake the mouse over the slide. The ring marks the pointer without advancing the slide. Once the ring disappears, the previous presentation effect remains unchanged.

### Grow cursor while shaking

Enable **Locator settings → Grow cursor while shaking** together with **Shake to find cursor**. The first gesture shows the usual ring. Keep shaking and the cursor grows with each deliberate reversal. Stop shaking and the enlarged cursor remains visible for the selected locator duration, then returns to normal.

- Draw a larger copy of the current pointer in the overlay. Keep its hotspot aligned with the actual click position. Leave the system cursor visible and its Windows settings untouched.
- Start at 1×. Each qualifying reversal within 700 ms of the previous stroke adds 0.25×, up to 4×. The ring expands as needed to frame the pointer.
- Each qualifying reversal restarts the duration, even at the limit. A gap longer than 700 ms ends the sequence. Ordinary movement never extends it. Use the same timing with reduced motion, keeping the ring at its original size.
- Turning growth off removes the enlarged copy immediately. A button press, hidden pointer, display reconfiguration, or disabling shake cancels the shake effect and resets its scale. If the pointer image cannot be reproduced reliably, show only the ring.

### Gesture recognition

These initial thresholds are for testing. Distances use device-independent pixels (DIP) so sensitivity can be compared across scaling levels.

| Sensitivity | Minimum travel per direction | Reversals within 700 ms |
| --- | ---: | ---: |
| Low | 72 DIP | 4 |
| Medium | 48 DIP | 3 |
| High | 28 DIP | 3 |

- Track the dominant axis of each gesture, horizontal or vertical. Count a reversal only after a full stroke in the new direction. At Medium, four alternating strokes of 48 DIP each qualify.
- Ignore small corrections and single fast movements. Clear the gesture when a mouse button is held, the cursor is hidden, the display layout changes, or the feature is disabled.
- Use continuous desktop coordinates across monitor boundaries. A change in scale alone must never count as motion.
- Show one ring per gesture. With growth off, further strokes cannot extend it. After the ring disappears, discard gesture history and wait one second before accepting a new gesture.
- **Find cursor now** and the optional shortcut bypass the cooldown and show a normal ring for the selected duration without enabling shake tracking. Dismiss the menu first. A manual request replaces any ongoing shake effect.

## Tray controls

Left-click toggles the selected presentation effect. Hover to see which features are active and what left-click will do. Right-click opens the menu. The locator and click indicators work independently of highlighting.

```text
TrayPointer
  Find cursor now
  ────────────────────────────
  Highlight pointer
  Pointer style              >
  Show mouse clicks
  Appearance                 >
  ────────────────────────────
  Shake to find cursor
  Locator settings           >
  ────────────────────────────
  Start with Windows
  Exit

Locator settings
  Shake sensitivity          >
  Grow cursor while shaking
  Locator duration           >
  Ring color                 >
  Ring size                  >
  Find cursor shortcut       >
```

| Presentation feature | Intended behavior |
| --- | --- |
| Highlight pointer | Toggle the selected style. Off at startup unless previously enabled. |
| Pointer style | Choose Halo, Laser dot, or Circle. Circle draws a 3 DIP outline with a transparent center. The system pointer stays visible. |
| Show mouse clicks | Mark left and right clicks with distinct rings that stay at the click position as the pointer moves. Off by default. |
| Appearance | Adjust color, size, and opacity. Size shows nine diameters for the selected style. Halo and Circle range from 24 to 104 DIP (default 52), Laser dot from 5 to 24 DIP (default 12). Switching styles keeps the same relative size. |

The locator temporarily takes visual priority over the selected style. It must not change the selected style or the saved on/off state.

## Implementation and resource targets

- Build a standalone x64 executable with C++17, MinGW-w64, Win32 and GDI using a reproducible `build.cmd`. Embed assets and reuse [TrayCommon.h](../TrayCommon.h) and [TrayStartup.h](../TrayStartup.h). Require no installer, helper service, separate runtime or administrator rights.
- Prevent duplicate instances and restore the tray icon after Explorer restarts. Keep **Start with Windows** per user and off by default. Use English labels and an icon recognizable in both themes and at different scales.
- Use `RegisterHotKey` only when the shortcut is enabled. If registration fails, explain the conflict and leave the shortcut inactive. Release it when disabled or on exit.
- Draw a small transparent, click-through overlay around the pointer. Keep it inside the current display bounds as far as possible without shifting the ring away from the pointer. Support negative desktop coordinates and per-monitor DPI.
- Listen for input only while a feature needs it. With all effects off, wait for Windows messages without a polling timer. Retain only a short, fixed-size gesture history in memory.
- Raw Input delivers mouse reports to the tray window without installing a global low-level hook. TrayPointer samples the Windows cursor position for each relevant report so gestures reflect desktop motion. Under heavy load, several queued reports can share a position and a fast reversal can be missed. Click-only mode discards movement reports immediately.
- Redraw only when the visible effect changes. Use one-shot expiry timers and run animation timers only during visible transitions. Stop unused timers and input subscriptions immediately. Do not log pointer paths or transmit input.
- Store preferences for the current user under `HKCU\Software\TrayTools\TrayPointer`. Save only explicit setting changes.
- Test projector duplication, extended desktops, and screen sharing separately. Capture of the overlay in a shared application window is not guaranteed.

| Enabled feature | Input needed | Timer use |
| --- | --- | --- |
| All off or shortcut only | No mouse input | None while idle |
| Shake detection | Movement and button state | Compare event timestamps without polling |
| Halo, Laser dot, or Circle | Movement | None for a steady effect |
| Click indicators | Button events only where supported | Only while marks are visible |
| Visible locator | Movement and any active gesture tracking | Expiry and fade only |

### Release measurements

Aim for **under 3 MiB of private bytes** and **under 0.1% of one logical CPU while idle**. Target zero periodic redraws with a stationary pointer, zero settings writes during movement and zero network traffic.

Measure a settled release build with features disabled, enabled but idle, and active. Record Windows version, hardware, options and test duration. Report private bytes separately from working set, plus CPU time, wake-ups, disk writes and network activity. Compare motion at 125, 1000 and 8000 Hz where hardware permits. Document any missed targets and unavailable tests.

The first idle check on Windows 11 build 26100 (AMD Ryzen 7 5800X, all options off) measured 1.63 MiB private bytes and 10.87 MiB working set after a 3 s warm-up and a 20 s sample. The process CPU counter showed no measurable increase over that interval. This short sample does not establish zero cost. A second launch exited and the first process closed cleanly.

Active CPU, wake-ups, disk and network activity, different polling rates and a direct performance comparison with a low-level hook remain unmeasured. Multi-display, capture, resume and real-device gesture checks below still need manual verification.

## Build and test

Install an x64 MinGW-w64 toolchain with C++17 and put `g++` on PATH. Exit TrayPointer before rebuilding. From the repository root in PowerShell, run

```powershell
.\TrayPointer\build.cmd
.\TrayPointer\test.cmd
```

Only `TrayPointer.exe` is needed to run the tool. Tests use synthetic movement, briefly register mouse input and create off-screen overlays. They check GDI and USER handle counts across 100 cycles without changing saved preferences or moving the pointer.

## Acceptance checks for the first build

| Test | Expected result |
| --- | --- |
| Shake with all features off | No overlay or gesture tracking |
| Enable only shake detection and perform the Medium gesture | One ring appears for 1.5 seconds and disappears |
| Move quickly in one direction, select text, or drag a window | No locator and no interrupted input |
| Keep shaking with growth off | The ring expires on schedule. A fresh gesture works after the cooldown. |
| Keep shaking for several seconds with growth on | One ring stays visible. The pointer grows progressively to 4× without moving its hotspot. |
| Stop shaking at maximum size, then shake again after cooldown | The effect expires after the selected duration. The next gesture starts at 1×. |
| Disable growth mid-gesture or test with Windows animations off | No enlarged copy remains. The ring still identifies the pointer. |
| Try diagonal shakes and a touchpad, then draw, navigate a spreadsheet and use a game with a hidden cursor | Deliberate strokes on the dominant axis qualify. Ordinary corrections, drags and hidden-cursor input do not. |
| Use the shortcut with shake off, then test a shortcut conflict | The ring works independently. A conflict is reported without taking over another shortcut. |
| Shake on a second monitor at a different scale | The ring stays centered on the correct pointer position |
| Trigger the locator while the laser dot is active | The dot returns automatically afterward |
| Disable the locator during an effect and restart TrayPointer | The ring disappears immediately and the setting stays off |
| Leave the pointer still for one minute | No periodic redraws or growing GDI handle count |
| Repeat effects and menu operations | Memory and GDI/USER handle counts stabilize. |
| Restart Explorer, resume from sleep or disconnect a monitor | One working icon remains. No stale overlay or partial gesture survives resume or a layout change. |
| Launch with clean settings, launch again, change preferences, exit and reopen | One instance runs. Effects and startup default to off. Explicit choices persist and exit releases all resources. |

Testing **Start with Windows** changes the current user's startup configuration. Record the original setting and restore it after testing.
