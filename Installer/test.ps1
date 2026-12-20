param([string]$Package = "dist/TrayTools-1.5.0-x64.msi")
$ErrorActionPreference = 'Stop'
Push-Location "$PSScriptRoot\.."
try {
    $msi = (Resolve-Path -LiteralPath $Package).Path
    [xml]$spec = Get-Content Installer/Package.wxs -Raw
    [xml]$programs = Get-Content Installer/programs.xml -Raw
    [xml]$packageConfig = Get-Content Installer/installer.xml -Raw
    $rules = $programs.'artifact-configuration'.'zip-file'.'pe-file'
    $rule = $packageConfig.'artifact-configuration'.'zip-file'.'msi-file'
    $exes = Get-ChildItem .build/stage/Tray*/Tray*.exe
    if ((Compare-Object $rules.path $exes.Name) -or $rule.path -ne (Split-Path $msi -Leaf)) {
        throw 'SignPath file list differs from the build'
    }
    foreach ($pe in $rules) {
        if ($pe.'product-name' -ne 'TrayTools' -or $pe.'product-version' -ne $spec.Wix.Package.Version) {
            throw 'Update SignPath program metadata'
        }
    }
    $wi = New-Object -ComObject WindowsInstaller.Installer
    $db = $wi.OpenDatabase($msi,0)
    $info = $db.SummaryInformation(0)
    if ($info.Property(3) -ne $rule.subject -or $info.Property(4) -ne $rule.author) {
        throw 'MSI summary differs from SignPath configuration'
    }
    foreach ($key in 'ProductName','ProductVersion') {
        $view = $db.OpenView("SELECT Value FROM Property WHERE Property = '$key'")
        $view.Execute()
        $value = $view.Fetch().StringData(1)
        $view.Close()
        if (($key -eq 'ProductName' -and $value -ne 'TrayTools') -or
            ($key -eq 'ProductVersion' -and $value -ne $spec.Wix.Package.Version)) {
            throw "Unexpected MSI $key"
        }
    }
    Write-Host 'SignPath artifact names and metadata match the build.'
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
