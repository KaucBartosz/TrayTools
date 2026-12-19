# TrayTools design philosophy

[Back to TrayTools](README.md)

**Make one frequent Windows task easy to reach. Spend as little as possible while the user is doing something else.**

Before adding a tool, finish this sentence in plain language. “When I click this icon, I can ___.” If the answer lists several unrelated jobs, narrow the scope. If an existing tool already owns the task, consider adding an option there.

## Keep each tool independent

- Ship one self-contained executable for Windows 10 and 11 x64. Users can run any combination of tools without an installer, launcher, helper service, or separately installed runtime.
- Use C++17, native Win32 APIs, and MinGW-w64. Keep a reproducible `build.cmd` in the tool's directory and embed required assets in the executable.
- Share source code at build time. Reuse [TrayCommon.h](TrayCommon.h) and [TrayStartup.h](TrayStartup.h) where they fit. Each executable should still work when copied out of the repository.
- Discover devices and capabilities at runtime. A new user should never have to edit source code to replace a developer's device ID, username, or local path.

## Make the tray predictable

| Interaction | Convention |
| --- | --- |
| Left-click | Perform the main action or open a compact status panel. |
| Right-click | Show settings and commands. Put **Start with Windows** near the bottom and **Exit** last. |
| Hover | Explain the current state or the next action in a short tooltip. |
| Wheel or middle-click | Offer a shortcut only when it fits the task. Keep it local to the icon and make unexpected changes opt-in. |

Use English by default. Keep icons recognizable at small sizes, in light and dark themes, and at different display scales. Pair color with a shape, label, or tooltip. Restore icons after Explorer restarts and prevent duplicate instances.

## Let idle tools sleep

Every feature should justify its CPU time, memory, wake-ups, disk writes, and network traffic. Start with Windows notifications and a blocking message loop. Use a timer only when the task needs a fresh measurement or a bounded retry.

- **TrayAudio** can wait for an endpoint notification before rebuilding its device list.
- **TrayNetwork** needs periodic samples in Eco mode. It can stop drawing the graph as soon as the panel closes.
- **TrayPointer** should listen for movement only while a feature needs it. A stationary pointer should produce no continuous redraws.

Bound in-memory history, release unused handles, and save preferences only when they change. Stop timers, hooks, and subscriptions when their feature is disabled. Keep slow operations off the tray's message loop.

## Leave control with the user

- Run as a standard user. Keep startup optional, per user, and off on first launch.
- Ask users to opt in to automation that changes their desktop, audio, or input behavior. Explain how to stop it. A deliberate manual choice should take precedence over automatic recovery.
- Keep settings local and document where they live. Avoid telemetry, ads, automatic updates, and background network requests unrelated to the tool's purpose.
- If a feature needs an external service or active probes, document the destination, frequency, and off switch. If a target is ambiguous, leave it unchanged and tell the user why.

## Measure before release

For a simple utility, aim for **under 3 MiB of private bytes** and **under 0.1% of one logical CPU while idle**. These are engineering targets. A monitoring or rendering feature can justify a different budget if its cost is measured and documented.

1. Measure the release build after startup settles. Record the Windows version, hardware, enabled options, and test duration. Report private bytes separately from the working set.
2. Compare idle, active, and disabled states. Check CPU time, wake-ups, disk writes, and network activity. A short sample with no measurable CPU time does not establish zero cost.
3. Repeat the main action and open and close menus or panels. Check that memory and GDI/USER handle counts stabilize. Test sleep and resume, Explorer restart, and relevant device changes.
4. Verify a clean first launch, settings persistence, and a clean exit. Document controls, defaults, limitations, build steps, and tests. Flag tests that change real system settings.

If a new feature makes every idle instance more expensive, first look for a way to pay that cost only while the feature is in use.
