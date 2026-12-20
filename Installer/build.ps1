param([string]$SignedDirectory)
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
    $apps = 'TrayAudio','TrayMediaControl','TrayNetwork','TrayPointer','TrayProjector','TrayShortcut','TrayToolsManager'
    if ($SignedDirectory) {
        & "$PSScriptRoot/verify.ps1" -Directory $SignedDirectory -Signed
    }
    foreach ($app in $apps) {
        $dest = "$stage\$app"
        New-Item -ItemType Directory -Force $dest | Out-Null
        if ($SignedDirectory) {
            Copy-Item "$SignedDirectory/$app.exe" "$dest/$app.exe" -Force
            continue
        }
        Get-ChildItem "$app\*" -Include *.cpp,*.h,*.rc,*.gray,*.ico,*.manifest,build.cmd | Copy-Item -Destination $dest
        if ($app -eq 'TrayAudio') { Copy-Item "$app\ikony" $dest -Recurse -Force }
        & "$dest\build.cmd"
        if ($LASTEXITCODE) { throw "Build failed for $app" }
    }
    if (!$SignedDirectory) {
        New-Item -ItemType Directory -Force .build/portable | Out-Null
        foreach ($app in $apps) { Copy-Item "$stage/$app/$app.exe" .build/portable }
        & "$PSScriptRoot/verify.ps1" -Directory .build/portable
    }
    & $wix build Installer\Package.wxs -arch x64 -ext WixToolset.UI.wixext -culture pl-PL -intermediateFolder .build\obj -o dist\TrayTools-1.6.0-x64.msi
    if ($LASTEXITCODE) { throw 'MSI build failed' }
} finally { Pop-Location }
