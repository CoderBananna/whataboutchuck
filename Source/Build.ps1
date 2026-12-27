# Build Windows x64 Flight Deck with a UCRT64 GCC and the .NET Framework.
param([string]$Toolchain='', [switch]$OnlyLauncher)
$ErrorActionPreference='Stop'
if ($Toolchain) { $env:Path = (Join-Path $Toolchain 'bin')+';'+$env:Path }
Push-Location -LiteralPath $PSScriptRoot
try {
    if (!$OnlyLauncher) {
        & .\BuildCatalog.ps1 -Toolchain $Toolchain
        $res=Join-Path ([IO.Path]::GetTempPath()) (([guid]::NewGuid().ToString('N'))+'.o')
        try {
        & windres.exe Flight.rc -o $res
        if ($LASTEXITCODE) { throw 'Could not bind flight icon and DPI manifest.' }
        & g++.exe -std=gnu++17 -O3 -s -fno-use-linker-plugin -IDOSBox -DVECTOR_PASS -DNEW_GROUND -DNEW_GAUGES -DNEW_SKIN -DNEW_ATTITUDE -DNEW_LETTERS -DWORLD3 AirCombat.cpp formation_net.cpp Art.cpp visor.cpp headset.cpp ../Engine/openxr_loader.dll -ld3d11 -ldxgi -ld3dcompiler_47 $res ../Engine/test.dll -lSDL2 -lws2_32 -lwindowscodecs -lole32 -lgdi32 -mwindows -o ../Engine/Sortie.exe
        if ($LASTEXITCODE) { throw 'The flight host did not compile.' }
        } finally { if (Test-Path -LiteralPath $res) { Remove-Item -LiteralPath $res } }
    }
    $fx=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319'
    $options=@('/nologo','/target:winexe','/optimize+','/platform:x64','/codepage:65001','/win32icon:Deck.ico',
        '/resource:Explorer.xaml,Explorer.xaml','/resource:Deck.xaml,Deck.xaml','/resource:Sabre.png,Sabre.png','/resource:Disks.txt,Disks.txt',
        '/r:System.Xaml.dll','/r:System.IO.Compression.dll','/r:System.IO.Compression.FileSystem.dll',
        "/r:$fx\WPF\WindowsBase.dll","/r:$fx\WPF\PresentationFramework.dll","/r:$fx\WPF\PresentationCore.dll",
        '/out:..\Flight Deck.exe','Deck.cs','Library.cs','Gravis.cs','Explorer.cs')
    & "$fx\csc.exe" @options
    if ($LASTEXITCODE) { throw 'The launcher did not compile.' }
} finally { Pop-Location }
