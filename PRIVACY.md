# TrayTools privacy policy

TrayTools runs locally on Windows. The tools do not send usage analytics, crash reports, shortcut lists or device names to the project maintainers. There is no TrayTools account or hosted backend.

## Network activity

**TrayNetwork** is optional. When running with default settings, it sends ICMP echo requests every 15 seconds in Eco mode to measure latency. The primary destination is Cloudflare (1.1.1.1 or 2606:4700:4700::1111). A failed probe can trigger a Google fallback (8.8.8.8 or 2001:4860:4860::8888). The destination sees the source IP address, timing and a fixed TrayNetwork payload. These are pings, not DNS queries. Local traffic counters and measurement history are not uploaded to the maintainers.

To avoid these probes, leave TrayNetwork uninstalled or do not launch it. To stop probes while it runs, turn off **Monitor ping** or select **Ultra Eco**. You can [change the targets](TrayNetwork/README.md). See the [Cloudflare](https://www.cloudflare.com/privacypolicy/) and [Google](https://policies.google.com/privacy) privacy policies or those of the targets you select.

**TrayShortcut** opens targets you configure. Windows may contact remote hosts to resolve paths or icons. Websites and applications you open have their own privacy practices. Review imported layouts before opening targets.

## Local information and controls

**TrayMediaControl** can show track details provided by the current Windows media session. Optional audio-reactive animations read the default playback mix locally, which can include other apps. Samples are processed in memory and are never saved or uploaded. Classic icons and decorative animations do not capture audio.

The utilities use Windows APIs to access the devices, playback session, displays, pointer movements, network counters and shortcuts needed for their functions. Settings are stored per user in the registry or local configuration files. TrayNetwork also supports a portable INI file. TrayShortcut layouts and exported files can contain unencrypted paths, URLs, arguments and icons. Keep secrets out of them. Clipboard actions place the selected data on the Windows clipboard, subject to your Windows clipboard settings.

**Start with Windows** creates a per-user Startup shortcut or, for TrayNetwork, a per-user Run entry. Turn it off in the manager or the relevant utility. Uninstallation may retain settings. To remove saved data, exit the tools, remove only their own settings under `HKCU\Software\TrayTools`, remove your TrayNetwork INI and delete any exports you no longer want.

GitHub hosts the code, releases and public [issue tracker](https://github.com/KaucBartosz/TrayTools/issues). [GitHub's privacy statement](https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement) applies there. Do not post private paths, addresses, tokens or unredacted layouts in issues.
