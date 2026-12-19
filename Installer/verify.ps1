param(
    [Parameter(Mandatory)][string]$Directory,
    [switch]$Signed,
    [switch]$Installer
)
$ErrorActionPreference = 'Stop'
[xml]$spec = Get-Content "$PSScriptRoot/Package.wxs" -Raw
$version = $spec.Wix.Package.Version
$names = @('TrayAudio','TrayMediaControl','TrayNetwork','TrayPointer','TrayProjector','TrayShortcut','TrayToolsManager')
$expected = @($names | ForEach-Object { "$_.exe" })
if ($Installer) { $expected = @("TrayTools-$version-x64.msi") }
$actual = @(Get-ChildItem -LiteralPath $Directory -Force)
if ($actual.Count -ne $expected.Count -or (Compare-Object $actual.Name $expected)) {
    throw "Unexpected files in $Directory"
}
foreach ($item in $actual) {
    if ($item.PSIsContainer -or $item.LinkType) { throw "Expected regular file: $item" }
    if (!$Installer) {
        $v = $item.VersionInfo
        if ($v.ProductName -cne 'TrayTools' -or $v.ProductVersion -ne $version -or
            $v.FileDescription -cne $item.BaseName -or !$v.FileVersion -or
            "$($v.ProductMajorPart).$($v.ProductMinorPart).$($v.ProductBuildPart)" -ne $version) {
            throw "Unexpected product metadata: $item"
        }
    }
    if ($Signed) {
        $sig = Get-AuthenticodeSignature -LiteralPath $item.FullName
        if ($sig.Status -ne 'Valid' -or !$sig.TimeStamperCertificate -or
            $sig.SignerCertificate.Subject -notmatch '(^|, )O="?SignPath Foundation"?(,|$)') {
            throw "Invalid, untimestamped or unexpected signature: $item"
        }
    }
    Write-Host "Verified $($item.Name)"
}
