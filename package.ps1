param([Parameter(Mandatory)][string]$ToolchainBin,[Parameter(Mandatory)][string]$MakeNSIS)
$ErrorActionPreference = 'Stop'
& "$PSScriptRoot/build.ps1" -ToolchainBin $ToolchainBin
$dir = "$PSScriptRoot/build"
$files = 'NASVIdeo.exe','LICENSE','Terms-ja.txt','Terms-en.txt','LLVM-License.txt','NSIS-COPYING.txt','Readme.txt'
foreach ($file in $files[4..6]) {
    Copy-Item "$PSScriptRoot/installer/$file" $dir -Force
}
$paths = foreach ($file in $files) { Join-Path $dir $file }
Compress-Archive -LiteralPath $paths -DestinationPath "$dir/NASVIdeo-0291-Windows-Portable-x64.zip" -Force
& $MakeNSIS /V2 "$PSScriptRoot/installer/rc.nsi"
if ($LASTEXITCODE) { throw "NSIS failed" }
Move-Item "$PSScriptRoot/installer/NASVIdeo-0291-Windows-Setup-x64.exe" $dir -Force
