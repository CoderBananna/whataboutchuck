# Build the offline, per-user Windows installer from a complete portable ZIP.
# Flight Deck.exe must sit directly inside the ZIP. No DOS game files belong here.
[CmdletBinding()]
param(
    [string]$Payload = (Join-Path $PSScriptRoot 'payload.zip'),
    [string]$Output = (Join-Path $PSScriptRoot 'Setup.exe'),
    [string]$Version = '7.6.0',
    [switch]$Check
)
$ErrorActionPreference = 'Stop'
$Payload = (Resolve-Path -LiteralPath $Payload).Path
$Output = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
if ($Output -eq $Payload -or [IO.Path]::GetExtension($Output) -ne '.exe') { throw 'Choose a separate EXE for setup.' }
if ($Version -notmatch '^\d+\.\d+\.\d+(\.\d+)?$') { throw 'Use a numeric version such as 1.0.0.' }
$framework = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319'
$compiler = Join-Path $framework 'csc.exe'
$source = Join-Path $PSScriptRoot 'Setup.cs'
$icon = Join-Path $PSScriptRoot 'Deck.ico'
$parent = Split-Path -LiteralPath $Output
$null = [IO.Directory]::CreateDirectory($parent)
$stage = Join-Path $parent ('.setup-' + [Guid]::NewGuid().ToString('N'))
$null = [IO.Directory]::CreateDirectory($stage)

function Invoke-DeckCompiler([string[]]$Flags) {
    & $compiler @Flags @common
    if ($LASTEXITCODE -ne 0) { throw 'Setup compilation failed.' }
}
try {
    Add-Type -AssemblyName System.IO.Compression
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $manifest = Join-Path $stage 'files.txt'
    $remove = Join-Path $stage 'Remove.exe'
    $versionFile = Join-Path $stage 'Version.cs'
    $versionSource = '[assembly:System.Reflection.AssemblyVersion("' + $Version + '")]'
    [IO.File]::WriteAllText($versionFile, $versionSource)
    $inventory = [Collections.Generic.List[string]]::new()
    $names = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    $zip = [IO.Compression.ZipFile]::OpenRead($Payload)
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        foreach ($entry in $zip.Entries) {
            $name = $entry.FullName.Replace('/', '\')
            if ($name.EndsWith('\')) { continue }
            if (!$name -or $name -match '[:\x00-\x1f]' -or ($name.Split('\') -match '(^$|[ .]$)') -or !$names.Add($name)) {
                throw "Unexpected or duplicate ZIP path $name"
            }
            if (($name -split '\\')[-1] -match '^((un)?yeager\.(exe|cfg)|[1-4][ab]\.lib|combat\.bat|install\.bat|part_two\.bat|Uninstall Flight Deck\.exe)$') {
                throw "Remove the DOS game files or previous setup helper from the ZIP ($name)."
            }
            $file = $entry.Open()
            try { $hash = [BitConverter]::ToString($sha.ComputeHash($file)).Replace('-', '') }
            finally { $file.Dispose() }
            $inventory.Add($hash + ' ' + $name)
        }
    } finally { $sha.Dispose(); $zip.Dispose() }
    if (!$names.Contains('Flight Deck.exe')) { throw 'Flight Deck.exe must be at the top level of the ZIP.' }
    [IO.File]::WriteAllLines($manifest, $inventory)
    $common = @('/nologo', '/platform:x64', '/optimize+', '/utf8output', '/codepage:65001',
        "/win32icon:$icon", '/r:System.IO.Compression.dll', '/r:Microsoft.CSharp.dll',
        "/r:$framework\WPF\PresentationFramework.dll", "/r:$framework\WPF\PresentationCore.dll",
        "/r:$framework\WPF\WindowsBase.dll", '/r:System.Xaml.dll', "/resource:$manifest,files",
        $source, $versionFile)
    Invoke-DeckCompiler @('/target:winexe', '/define:REMOVE', "/out:$remove")
    $kitResources = @("/resource:$Payload,payload", "/resource:$remove,remove")
    if ($Check) {
        $test = Join-Path $stage 'Test.exe'
        Invoke-DeckCompiler ($kitResources + @('/target:exe', '/define:TEST', "/out:$test"))
        & $test
        if ($LASTEXITCODE -ne 0) { throw 'Setup tests failed.' }
    }
    Invoke-DeckCompiler ($kitResources + @('/target:winexe', "/out:$Output"))
    Write-Output "Built $Output ($($inventory.Count) payload files)."
} finally {
    $resolvedStage = [IO.Path]::GetFullPath($stage)
    if ([IO.Path]::GetDirectoryName($resolvedStage) -eq $parent -and [IO.Path]::GetFileName($resolvedStage) -match '^\.setup-[a-fA-F0-9]{32}$') {
        Remove-Item -LiteralPath $resolvedStage -Recurse -Force
    }
}
