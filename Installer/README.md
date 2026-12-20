# TrayTools for Windows 10 and 11 x64

[TrayTools](../README.md) · [Latest release](https://github.com/KaucBartosz/TrayTools/releases/latest)

Open **TrayTools-1.6.0-x64.msi**, select any of the six tools and choose **Zastosuj**. The Polish installer includes TrayTools Manager with every selection. It installs under `%LOCALAPPDATA%\Programs\TrayTools` for the current user. Close running tools before changing the installation.

Open **TrayTools Manager** from Start. On Polish Windows the controls are **Uruchom** and **Uruchom z Windows**. Other languages use English. The manager does not stay resident. The individual EXEs also work without installation.

[![Start TrayAudio and enable it at sign-in in TrayTools Manager](../TrayToolsManager/docs/start.gif)](../TrayToolsManager/README.md)

Run the same MSI again to change tools or remove the suite. Removal attempts to clear matching startup entries and retains user settings. If a startup conflict appears, check whether a portable copy already starts at login. Remove that entry from the original tool before enabling the installed copy.

## Build and test

Use PowerShell 7 from the repository root with MinGW-w64 UCRT64 (g++, windres), .NET 8 SDK and NuGet access. The build downloads WiX 5.0.2 and its UI extension locally. It builds from source in a staging directory so running development copies can stay open.

```powershell
$env:Path = "C:\msys64\ucrt64\bin;$env:Path"
.\Installer\build.ps1
.\Installer\test.ps1
```

The MSI is in `dist`. Distribute the MSI without its debugging symbols. The tests compare the extracted payload with the build, check the manager using temporary shortcuts, and open the MSI selection dialog three times without installing. For a release, also test installation, Start search, sign-in, changing components and uninstall in a clean Windows profile. Sign the release binaries and MSI with your publishing certificate. For a major upgrade increment the MSI version and generate a new ProductCode while keeping UpgradeCode and existing component GUIDs stable.

The logo source is [TrayTools.svg](../TrayToolsManager/TrayTools.svg). To regenerate the included PNG and ICO run `python TrayToolsManager/icon.py` with PyMuPDF and Pillow.

## Code signing policy

[Code signing policy](../CODE_SIGNING.md) · [Privacy policy](../PRIVACY.md) · [SignPath setup](SignPath.md)

The public 1.6.0 installer is unsigned. TrayNetwork sends ICMP probes to Cloudflare and, on failure, Google by default when running. Deselect it to skip installation or disable **Monitor ping** in its menu.
