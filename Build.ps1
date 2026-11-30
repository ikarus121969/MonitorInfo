param(
    [switch]$SkipPackage,
    [string]$Generator = 'Visual Studio 17 2022'
)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
if (Test-Path 'dist/RainMonitorInfo.rmskin') { Remove-Item -LiteralPath 'dist/RainMonitorInfo.rmskin' -Force }
function Invoke-Checked([string]$Exe, [string[]]$Arguments) {
    & $Exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Exe failed with exit code $LASTEXITCODE" }
}
foreach ($arch in @('Win32','x64')) {
    $label = if ($arch -eq 'Win32') { '32bit' } else { '64bit' }
    $build = "build/$arch"
    Invoke-Checked cmake @('-S','.','-B',$build,'-G',$Generator,'-A',$arch)
    Invoke-Checked cmake @('--build',$build,'--config','Release')
    Invoke-Checked ctest @('--test-dir',$build,'-C','Release','--output-on-failure')
    $target = "dist/Plugins/$label"
    New-Item -ItemType Directory -Force $target | Out-Null
    Copy-Item "$build/Release/RainMonitorInfo.dll" "$target/RainMonitorInfo.dll" -Force
}
Copy-Item Skins dist -Recurse -Force
if (!$SkipPackage) {
    Invoke-Checked python @('Package.py')
}
Write-Host 'Build completed. See dist/.'
