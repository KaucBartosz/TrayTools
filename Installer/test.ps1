param([string]$Package = "dist/TrayTools-0.5.0-x64.msi")
$ErrorActionPreference = 'Stop'
Push-Location "$PSScriptRoot\.."
try {
    $msi = (Resolve-Path -LiteralPath $Package).Path
    $dir = ".build\verify-$([guid]::NewGuid())"
    & .build\tools\wix.exe msi decompile $msi -x $dir -o "$dir.wxs"
    if ($LASTEXITCODE) { throw 'MSI extraction failed' }
    $expected = Get-FileHash .build\stage\Tray*\Tray*.exe,LICENSE
    $actual = Get-FileHash "$dir\File\*"
    if ($expected.Count -ne 8 -or (Compare-Object $expected.Hash $actual.Hash)) {
        throw 'Package contents differ from the build'
    }
    'All seven executables and LICENSE match the build.'
    Push-Location TrayToolsManager
    try {
        windres Manager.rc -o ..\.build\test.o
        if ($LASTEXITCODE) { throw 'Resource compilation failed' }
        g++ -std=c++17 -Wall -Wextra -municode -static Test.cpp ..\.build\test.o -o ..\.build\TestManager.exe -lshell32 -lole32 -luuid -ladvapi32 -lcomctl32 -lgdi32
        if ($LASTEXITCODE) { throw 'Manager test compilation failed' }
    } finally { Pop-Location }
    & .build\TestManager.exe
    if ($LASTEXITCODE) { throw 'Manager test failed' }
    g++ -std=c++17 -Wall -Wextra -static -municode Installer\Test.cpp -o .build\TestMSI.exe -lmsi
    if ($LASTEXITCODE) { throw 'Installer test compilation failed' }
    & .build\TestMSI.exe $msi
    if ($LASTEXITCODE) { throw 'MSI selection test failed' }
} finally { Pop-Location }
