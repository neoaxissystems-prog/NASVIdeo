param([string]$ToolchainBin = "")
$ErrorActionPreference = "Stop"
function Resolve-CompilerTool([string]$Name) {
    if ($ToolchainBin) { return (Resolve-Path (Join-Path $ToolchainBin $Name)).Path }
    return (Get-Command $Name -CommandType Application -ErrorAction Stop).Source
}
$rc = Resolve-CompilerTool "windres.exe"
$cc = Resolve-CompilerTool "clang++.exe"
$out = Join-Path $PSScriptRoot "build"
New-Item -ItemType Directory -Force $out | Out-Null
Push-Location (Join-Path $PSScriptRoot "src")
try {
    & $rc -i app.rc -o "$out/app.o"
    if ($LASTEXITCODE) { throw "Resource compilation failed" }
    & $cc -std=c++17 -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -municode -mwindows -O2 -static -fno-exceptions -fno-rtti -s app.cpp "$out/app.o" -o "$out/NASVIdeo.exe" -lole32 -luuid -loleaut32 -lshcore -lwindowscodecs -lpropsys -lcomctl32 -lmfuuid -lgdi32 -lbcrypt -lshell32 -lcomdlg32 -lshlwapi -lcabinet
    if ($LASTEXITCODE) { throw "Compilation failed" }
} finally { Pop-Location }
foreach ($lang in "ja","en") {
    Copy-Item "$PSScriptRoot/LICENSE.$lang.txt" "$out/Terms-$lang.txt" -Force
}
Copy-Item "$PSScriptRoot/LICENSE" $out -Force
Write-Output "$out/NASVIdeo.exe"
