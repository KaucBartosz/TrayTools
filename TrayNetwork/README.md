# TrayNetwork 0.3

[TrayTools](../README.md) · [Latest release](https://github.com/KaucBartosz/TrayTools/releases/latest)

Run [TrayNetwork.exe](TrayNetwork.exe) on Windows 10 or 11 x64 to monitor the interface Windows uses to reach the primary ping target. Counters include local network traffic. If there is no IPv4 route, the tool tries IPv6.

## Using the tray icon

| Action | Result |
| --- | --- |
| Hover | Show transfer rates, local IP, and ICMP results |
| Left-click | Open the statistics panel. Press Esc or click outside to close it. |
| Middle-click | Copy the local IP address |
| Right-click | Choose a profile, sampling intervals, icons, units, theme, or notifications |

![Click the network icon to see live transfer rates and the traffic graph](docs/traffic.gif)

The graph covers 60 seconds. Teal shows downloads and purple shows uploads. Both use the same scale, with the upper limit shown below the graph on the right. **Mb/s** switches from bytes to bits. Units scale by factors of 1,000.

**Additional icons** lets you display download, upload, and ping independently. Hover over a rounded value for the full reading. **Reset statistics** clears the graph and quality samples. Changing profiles, toggling ping, or changing the ping interval also starts a new series.

## Monitoring profiles

| Profile | Background transfer sampling | Active probes |
| --- | --- | --- |
| Eco (default) | Every 5 seconds | Every 15 seconds unless **Monitor ping** is off |
| Ultra Eco | No periodic sampling | None |

With the panel open, both profiles request a transfer reading every second. Opening the panel does not increase ping frequency. Ultra Eco takes a final reading when the panel closes. Its first rate after reopening is an average since the previous reading.

In Eco, a ping due before the next transfer sample also triggers a counter reading. A slow reply can delay the next sample. The backup target is checked only after a primary failure. Disabling ping also disables internet outage alerts.

## Reading the status icon

| Color | Default meaning |
| --- | --- |
| Gray | Paused, no data, or ping disabled |
| Green | Under 80 ms with no loss |
| Yellow | 80–149 ms with no loss |
| Orange | At least 150 ms, a missed reply, or at least 5% loss |
| Red | Three consecutive checks without a route, or three failed rounds against both targets while Windows also reports no internet |

Loss uses up to 20 recent primary probes. Jitter is the absolute difference between two consecutive successful round trips. Outage duration runs from confirmation to the first successful ICMP reply. Networks that block ICMP can delay recovery detection.

## Configuration

Settings default to `%LOCALAPPDATA%\TrayNetwork\TrayNetwork.ini`. For portable use, create `TrayNetwork.ini` beside the executable before launch. Set `UltraEco=1` before the first run to avoid active probes. **Start with Windows** uses the current user's Run key even in portable mode.

The following defaults apply when the file is absent. Restart the tool after editing the file.

```ini
[General]
Language=en
UltraEco=0
Megabits=0
Notifications=1
Icons=0
Theme=0

[Network]
PingEnabled=1
PingInterval=15000
TransferInterval=5000
Timeout=1500
PingTarget=1.1.1.1
BackupTarget=8.8.8.8
PingTarget6=2606:4700:4700::1111
BackupTarget6=2001:4860:4860::8888

[Thresholds]
WarningPing=80
CriticalPing=150
PacketLoss=5
FailedAttempts=3
```

- **Language** defaults to English. Set `Language=pl` for Polish.
- **Icons** adds together download (1), upload (2), and ping (4). The status icon always stays visible.
- **Theme** accepts system (0), light (1), or dark (2).
- **Intervals** are in milliseconds. Ping accepts 1,000–600,000, transfer 1,000–60,000, and timeout 100–5,000.
- **Targets** must be IP addresses of the corresponding family. The defaults use Cloudflare as primary and Google as backup.
- **Thresholds** require a warning value below the critical value, both within 1–5,000 ms. Packet loss accepts 1–100 percent and failed attempts accepts 2–10. Invalid settings fall back to defaults.

## Build and test

Follow the [build instructions](../README.md#building-from-source). Run `test.cmd` in this directory for local checks or `test.cmd live` for a network test. A live reading of `-1` means the measurement is unavailable.
