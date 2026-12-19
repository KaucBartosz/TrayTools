$ErrorActionPreference = 'Stop'
Push-Location "$PSScriptRoot\.."
try {
    $wix = '.build\tools\wix.exe'
    if (!(Test-Path $wix)) {
        dotnet tool install wix --version 5.0.2 --tool-path .build\tools
        if ($LASTEXITCODE) { throw 'WiX installation failed' }
    }
    if (!(Test-Path .wix\extensions\WixToolset.UI.wixext\5.0.2)) {
        & $wix extension add WixToolset.UI.wixext/5.0.2
        if ($LASTEXITCODE) { throw 'WiX UI installation failed' }
    }
    $stage = '.build\stage'
    New-Item -ItemType Directory -Force $stage,dist | Out-Null
    Copy-Item *.h,TrayVersion.rc $stage
    foreach ($app in 'TrayAudio','TrayMediaControl','TrayNetwork','TrayPointer','TrayProjector','TrayShortcut','TrayToolsManager') {
        $dest = "$stage\$app"
        New-Item -ItemType Directory -Force $dest | Out-Null
        Get-ChildItem "$app\*" -Include *.cpp,*.h,*.rc,*.ico,*.manifest,build.cmd | Copy-Item -Destination $dest
        if ($app -eq 'TrayAudio') { Copy-Item "$app\ikony" $dest -Recurse -Force }
        & "$dest\build.cmd"
        if ($LASTEXITCODE) { throw "Build failed for $app" }
    }
    & $wix build Installer\Package.wxs -arch x64 -ext WixToolset.UI.wixext -culture pl-PL -intermediateFolder .build\obj -o dist\TrayTools-0.5.0-x64.msi
    if ($LASTEXITCODE) { throw 'MSI build failed' }
} finally { Pop-Location }
