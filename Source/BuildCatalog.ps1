# Build the offline visual asset viewer alongside the flight host.
param([string]$Toolchain='')
$ErrorActionPreference='Stop'
$oldPath=$env:Path
try {
    if ($Toolchain) { $env:Path = (Join-Path $Toolchain 'bin')+';'+$oldPath }
    $out=Join-Path (Split-Path -Parent $PSScriptRoot) 'Engine'
    if (!(Test-Path -LiteralPath $out)) { New-Item -ItemType Directory -Path $out | Out-Null }
    & g++.exe -std=gnu++17 -O2 -s -fno-use-linker-plugin -municode -static -o (Join-Path $out 'Catalog.exe') (Join-Path $PSScriptRoot 'Catalog.cpp') (Join-Path $PSScriptRoot 'Art.cpp') -lwindowscodecs -lole32 -lgdi32
    if ($LASTEXITCODE) { throw 'The asset viewer did not compile.' }
} finally { $env:Path=$oldPath }
