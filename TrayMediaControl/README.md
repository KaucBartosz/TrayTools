# TrayMediaControl

[TrayTools](../README.md) · [Latest release](https://github.com/KaucBartosz/TrayTools/releases/latest)

Play or pause media and adjust the player's volume from the Windows notification area. Run [TrayMediaControl.exe](TrayMediaControl.exe) on Windows 10 or 11 x64, or select TrayMediaControl in the [TrayTools installer](../Installer/README.md).

## Animation gallery

Open **Appearance** and click a tile to switch to **Animated**. Browse 54 effects with **Previous** and **Next**, or filter by category. The gallery previews decorative loops. The selected tile follows live audio during playback. **Enable motion** and Windows motion settings also control the previews.

![25 new visualizers and performers in decorative mode](docs/visualizers.gif)

- **Favorite** adds a star to the selected tile. **Favorites** shows only starred animations.
- **Shuffle on track change** chooses a different favorite when the player reports a new title or artist. With no favorites it uses the whole gallery. One favorite keeps that animation selected. Shuffle pauses while Appearance is open. Players without track titles cannot trigger it.
- **Decorative** is the default. Choose **Audio level** for overall volume or **Frequency bands** to use **Bass**, **Mid** or **Treble**. Rainbow Spectrum, Piano and Boombox also display seven bands. The equalizer retains its own bar count.
- **Beat detection** emphasizes sudden rises in the selected signal. **Audio speed** varies animation speed with the signal. These controls are available on audio-driven scenes.
- **Rainbow** cycles through hues. **Color sync** follows the audio and selects Audio level if the effect was decorative. **Original** restores the usual palette.
- Each effect remembers its source, sensitivity, frame rate, frequency band, beat detection, audio speed, color mode and favorite status. Click **OK** to save. **Cancel** restores the previous settings.

## New in 1.5.0

Playback animations use more precise timing and skip duplicate tray updates. The equalizer keeps listening during silence and resumes as sound returns. Bad Apple!! reuses drawing buffers and a palette lookup table. [See the performance comparison](../.github/releases/v1.5.0.md).

## New in 1.4.0

Open **Appearance**, select an animation and click the **Foreground** and **Background** swatches or enter six-digit hex colors. Picking a background makes it opaque. Check **Transparent background** to show the taskbar behind the animation. **Swap colors** exchanges the two colors. **Reset colors** restores the selected effect's original palette. **Reset defaults** clears all custom palettes.

Click **OK** to save. Each animation remembers its colors across theme changes and restarts. Rainbow Bunny, Zombie, Santa in a sleigh, Fire, Fireworks, Pixel Cat, Pumpkin, Rocket and Jellyfish keep their own colors. Bad Apple!! maps the original shades of gray to the chosen colors. With transparency enabled, brighter pixels are more opaque.

## New in 1.3.0

Choose **Appearance → Animated → Bad Apple!!** to play the full 3-minute 39-second video loop in the tray. Select **15 fps** to see every embedded frame.

## New in 1.2.0

Choose **Appearance → Animated** to try four black-and-white animations — **Shadow Apple**, **Pirouette**, **Eye** and **Butterfly**.

## New in 1.1.0

Choose **Appearance → Animated → Rainbow Bunny** for a full-color pixel bunny with a waving rainbow trail during playback.

## New in 1.0.1

Right-click the tray icon and choose **Appearance**. To try a moving waveform, select **Studio** under **Theme** and start a song. Choose **Audio level** to make the waveform follow your Windows output. Click **OK** to keep your changes or **Cancel** to undo them.

The seven themes are Classic, Studio, Equalizer, Neon, Minimal, Vinyl and Recorder. Classic keeps the original green Play and blue Pause icons. Existing volume and startup settings carry over.

![All seven themes with enlarged icons for paused and playing media side by side](docs/themes.gif)

## First use

Start a song or video in your usual player. Look near the clock or open the tray overflow. The icon shows **what the next click will do**. While music is playing, click the blue bars to pause. Click the green triangle to resume.

![Click Pause to stop playback, then Play to resume](docs/playback.gif)

| Gesture | Action |
| --- | --- |
| Left-click | Play or pause the media session selected by Windows |
| Hover | Check the action, track details, playback time and app volume when available |
| Right-click | Open appearance, volume and startup settings or exit |
| Mouse wheel | Change the player's volume when wheel control is enabled |

Session tracking requires Windows 10 version 1809 or later and a compatible player. If the tooltip shows **Media key** or **No active media session**, a click sends the system play/pause key. The player decides whether to respond.

Play/pause uses the media session selected by Windows, including when a browser tab is in the background or its window is minimized. The player must continue to handle media commands. Left-click also works while Appearance is open.

## Customize the icon

The tray previews edits immediately. **Reset defaults** restores Classic. If you enable **Hide if no session**, run TrayMediaControl again to reopen Appearance when the icon is hidden.

| Display | Playing | Paused | Stopped |
| --- | --- | --- | --- |
| Show action (default) | Pause icon | Play icon | Play icon |
| Show status | Play icon | Pause icon | Square |
| Animated | Selected effect in the Pause color or its own palette | Play icon | Play icon |

Clicking always toggles play/pause, even with a square icon. Breathing varies the brightness of the selected Pause icon. Turn on **Separate no-session icon** to customize the idle state. Otherwise it uses Play.

- Pick from 22 built-in shapes for each row. **File...** loads a PNG or ICO by path. Keep the file in place. **Tint** uses the selected color and preserves transparency. Missing files fall back to built-in icons.
- Click a color swatch or type six hexadecimal digits. **Link colors** applies the Play color to Pause. Choose one of eight palettes, automatic contrast for the Windows taskbar theme, or the Windows accent.

Try **Circle play** and **Circle pause**, then choose the **Sunset** palette. Leave **Link colors** off to change each color independently.

![Appearance walkthrough showing the two circle icons, the Sunset palette and separate Play and Pause color edits](docs/appearance.gif)

## Animation and audio

Choose **Animated** and select Equalizer, Audio waveform, Sound waves, Sine wave, Pulse, Vinyl, Breathing, Rainbow Bunny, Shadow Apple, Pirouette, Eye, Butterfly, Bad Apple!!, Zombie, Snow, Santa in a sleigh, Fire, Fire (custom color), Fireworks, Ghost, Pixel Cat, Lightning, Rain, Heartbeat, Portal, Pumpkin, Rocket, Jellyfish or Digital Rain. **Decorative** plays a repeating animation without reading audio.

![Enlarged previews of the first seven effects at 10 fps](docs/effects.gif)

**Bad Apple!!** plays the full silent video loop in grayscale. The 16 × 12 picture keeps its original aspect ratio. The refresh rate controls smoothness without changing playback speed. With motion disabled, the icon shows a still from four seconds in. The video starts over when playback resumes.

**Snow** starts with white flakes on a transparent background. **Fire** uses a warm palette. **Fire (custom color)** builds four shades from your foreground color. Both Snow and Fire (custom color) support a custom background.

![Zombie, Snow, Santa in a sleigh, both fire palettes and Fireworks at 10 fps](docs/scenes.gif)

![Ghost, Pixel Cat, Lightning, Rain, Heartbeat, Portal, Pumpkin, Rocket, Jellyfish and Digital Rain](docs/more-scenes.gif)

**Rainbow Bunny** uses its own colors and leaves a waving rainbow trail during playback.

![Rainbow Bunny at 10 fps](docs/rainbow-bunny.gif)

**Shadow Apple** alternates between a floating apple and a bird in flight. **Pirouette**, **Eye** and **Butterfly** use the same black and white palette with different transitions.

![Shadow Apple, Pirouette, Eye and Butterfly at 10 fps](docs/shadow-effects.gif)

- **Animated** offers 5–15 frames per second. Turn off **Enable motion** to freeze the effect. Windows reduced motion also freezes it. The preview simulates playback when live frames are unavailable.
- Equalizer, Audio waveform and Sound waves can use **Audio level**. **Frequency bands** measures separate frequencies for the equalizer and uses the level for the other two. Sensitivity controls the response. The equalizer supports 3, 5 or 7 bars. Rounded tips require 3 or 5 bars.
- For **Fire**, **Fire (custom color)**, **Fireworks** and **Heartbeat**, select **Audio level** for overall volume or **Frequency bands** for the selected band (bass defaults to 80 Hz). Flames grow taller and the heart expands as the signal rises. Sudden increases trigger fireworks. Adjust sensitivity if bursts are too frequent or too rare. Choose **Decorative** to return to the loop.
- The tray skips identical meter frames. During silence, the meter keeps listening while the icon settles and stops refreshing. Normal playback uses a high-resolution timer when available. While a menu or the Appearance dialog is open, Windows message timers take over.
- Reactive modes read the default multimedia output mix through WASAPI loopback. Other applications can affect it and a player routed elsewhere may be absent. Samples stay in memory. If capture is unavailable the animation uses decorative frames. Capture stops when playback pauses or the tray icon is managed by TrayShortcut.

## Track details

Hover to request the player, artist, title, reported playback position, duration and app volume. Availability depends on the player and mixer. Long text is shortened to fit the Windows tooltip. Disable the hover details in Appearance to show only the action.

## Adjust the player's volume

1. Right-click the icon and enable **Adjust volume with the mouse wheel**. It starts off.
2. Choose **Volume step** to set the change per notch from 1 to 10 percentage points. The default is 2.
3. Scroll up or down over the icon. Each full notch counts, including during rapid scrolling. Volume stays between 0% and 100%.

![Two upward notches at the default step raise app volume from 40% to 42% and then 44%](docs/volume.gif)

Check the app in **Windows Volume Mixer** to see the change. The master volume and the slider on a web page stay where they were. Browser tabs may share the same mixer session.

If the tooltip shows **No matching audio session**, TrayMediaControl could not identify a single audio session for the selected player. It leaves volume unchanged. Try playing audio in just one app and check the tooltip again.

## Startup and settings

Right-click **Start with Windows** to toggle automatic startup. Turn it off before moving a portable copy. **Exit** closes TrayMediaControl. Appearance and wheel settings are saved per user under `HKCU\Software\TrayTools\TrayMediaControl`.

## Build and test

Close TrayMediaControl and run these commands from the repository root with MinGW-w64 UCRT64 on PATH.

```powershell
.\TrayMediaControl\build.cmd
.\TrayMediaControl\test.cmd
```

Tests use a temporary registry key, read media session information and briefly sample the default output for a loopback diagnostic. They leave playback and volume unchanged.

For an optional live playback check, run `.\Test.exe --clicks` from the TrayMediaControl directory while media is playing. This sends two tray click notifications and verifies that playback pauses and resumes.
