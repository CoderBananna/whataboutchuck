# SPDX-License-Identifier: GPL-2.0-or-later
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$BuildDir,
    [string]$Ucrt64 = 'C:\msys64\ucrt64',
    [ValidateRange(1,64)][int]$Jobs = 8,
    [switch]$Vanilla
)
$ErrorActionPreference='Stop'
$archive=Join-Path $PSScriptRoot 'DOSBox-core-d38fcb5.zip'
$expected='77C6813490AD0ABCB9E3AD02E888C30F725E928813D39657289037FD66A9E5BD'
if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $expected) {
    throw 'The DOSBox-core source archive differs from the supplied snapshot.'
}
$Ucrt64=(Resolve-Path -LiteralPath $Ucrt64).ProviderPath
if (Test-Path -LiteralPath $BuildDir) { throw 'Choose a new directory for this build.' }
$target=(New-Item -ItemType Directory -Path $BuildDir).FullName
$pathBefore=$env:Path
try {
    $env:Path=(Join-Path $Ucrt64 'bin')+';'+$pathBefore
    foreach ($item in 'git.exe','mingw32-make.exe','g++.exe','cc.exe','objdump.exe') {
        Get-Command $item -ErrorAction Stop | Out-Null
    }
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'local.mk') -Destination $target
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [System.IO.Compression.ZipFile]::ExtractToDirectory($archive,$target)
    $src=Join-Path $target 'source'
    if (!$Vanilla) {
        git.exe -C $src apply (Join-Path $PSScriptRoot 'Graphics.patch')
        if ($LASTEXITCODE -ne 0) { throw 'Cannot apply the graphics observer patch.' }
        git.exe -C $src apply (Join-Path $PSScriptRoot 'Sound.patch')
        if ($LASTEXITCODE -ne 0) { throw 'Cannot apply the sound mixer patch.' }
        if (!(Select-String -LiteralPath (Join-Path $src 'src\cpu\core_normal.cpp') -Pattern 'retro_yclip_set' -Quiet)) {
            throw 'The patch did not apply. Choose a new build directory outside any Git working tree.'
        }
    }
    $prefix=$Ucrt64.Replace('\','/')
    $log=Join-Path $target 'compile.log'
    Push-Location -LiteralPath (Join-Path $src 'libretro')
    try {
        mingw32-make.exe "-j$Jobs" -f ../../local.mk "UCRT_ROOT=$prefix" > $log
        if ($LASTEXITCODE -ne 0) { throw "Compilation failed. See $log" }
    } finally { Pop-Location }
    $core=Join-Path $target 'test.dll'
    $exports=objdump.exe -p $core
    $required=@('retro_run')
    if (!$Vanilla) {
        $required+=@('retro_flight_gain','retro_flight_sample','retro_yclip_set','retro_yterrain_watch','retro_yterrain_set',
                     'retro_yinstruments_watch','retro_yinstruments_set')
    }
    foreach ($symbol in $required) {
        if (!($exports -match (' '+$symbol+'$'))) { throw "Missing export $symbol in test.dll." }
    }
    Write-Output $core
} finally { $env:Path=$pathBefore }

