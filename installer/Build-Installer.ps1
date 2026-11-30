param([string]$OutputPath)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (!$OutputPath) {
    $OutputPath = Join-Path $root 'dist/RainMonitorInfo-Setup.exe'
}
$compiler = Join-Path $env:WINDIR 'Microsoft.NET/Framework/v4.0.30319/csc.exe'
$x86 = Join-Path $root 'dist/Plugins/32bit/RainMonitorInfo.dll'
$x64 = Join-Path $root 'dist/Plugins/64bit/RainMonitorInfo.dll'
foreach ($file in $compiler, $x86, $x64) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Required file missing: $file" }
}
& $compiler /nologo /target:winexe /platform:anycpu /reference:System.Windows.Forms.dll `
    "/out:$OutputPath" "/resource:$x86,RainMonitorInfo.x86.dll" `
    "/resource:$x64,RainMonitorInfo.x64.dll" (Join-Path $PSScriptRoot 'Setup.cs')
if ($LASTEXITCODE) { throw "Installer compilation failed with exit code $LASTEXITCODE." }
