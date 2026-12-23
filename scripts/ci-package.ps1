# Assemble a blueMSX+ distribution zip from MSBuild outputs.
# Ships the main executable plus the TraceWindow / Trainer / SimpleDebugger
# plugins, the bluemsx-mcp.exe MCP server with its guide and the BIOSDUMP.COM
# BIOS dumper. DeviceViewer is intentionally excluded.
#
# The entire blueMSX/ReleaseFiles/ tree is included so the zip is
# self-contained: end users no longer need to install upstream blueMSX
# first and overlay this fork on top.
#
# README.md, README.ja.md and blueMSX/changes.txt go to the zip root, the GPL
# text in LICENSE goes there as LICENSE.txt, and the licenses folder goes to
# licenses/ together with blueMSX/license.txt.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidateSet('Debug', 'Release', 'Final')][string]$Config,
    [Parameter(Mandatory)][ValidateSet('x64', 'Win32')][string]$Platform,
    [Parameter(Mandatory)][string]$OutZip,
    [switch]$IncludePdb
)
$ErrorActionPreference = 'Stop'

$repo = Split-Path -Parent $PSScriptRoot
$msvc = Join-Path $repo 'blueMSX/Make/msvc2022'

# The solution maps Final to Release for the plugin and MCP server projects.
$plugCfg = if ($Config -eq 'Final') { 'Release' } else { $Config }
$plugins = @('TraceWindow.dll', 'Trainer.dll', 'SimpleDebugger.dll', 'bluemsx-mcp.exe')

$exeName = 'blueMSX+.exe'
if ($Platform -eq 'x64') {
    $exeDir    = Join-Path $msvc "x64/$Config"
    $pluginDir = Join-Path $msvc "x64/$plugCfg/Tools"
}
else {
    # Win32 plugin OutDir convention mirrors x64: Make/msvc2022/<PluginCfg>/Tools.
    $exeDir    = Join-Path $msvc $Config
    $pluginDir = Join-Path $msvc "$plugCfg/Tools"
}

$exe = Join-Path $exeDir $exeName
if (-not (Test-Path $exe)) { throw "Executable not found: $exe" }

$stage = Join-Path ([IO.Path]::GetTempPath()) ('bmx-' + [guid]::NewGuid())
New-Item -ItemType Directory -Force -Path $stage | Out-Null
try {
    # Seed the stage with the entire ReleaseFiles tree: Machines/, Databases/,
    # Themes/, Keyboard Config/, Properties/, Shortcut Profiles/, Tools/Cheats/,
    # and top-level docs (cbios.txt etc.). Doing this first ensures the Tools/
    # dir exists before we drop the plugin DLLs into it below.
    $relRoot = Join-Path $repo 'blueMSX/ReleaseFiles'
    if (-not (Test-Path $relRoot)) { throw "ReleaseFiles not found: $relRoot" }
    Copy-Item -Path (Join-Path $relRoot '*') -Destination $stage -Recurse -Force

    foreach ($f in @('README.md', 'README.ja.md', 'blueMSX/changes.txt')) { Copy-Item (Join-Path $repo $f) $stage }
    Copy-Item (Join-Path $repo 'LICENSE') (Join-Path $stage 'LICENSE.txt')
    Copy-Item -Path (Join-Path $repo 'licenses') -Destination $stage -Recurse
    Copy-Item (Join-Path $repo 'blueMSX/license.txt') (Join-Path $stage 'licenses')

    Copy-Item $exe $stage
    if ($IncludePdb) {
        $pdb = Join-Path $exeDir ([IO.Path]::GetFileNameWithoutExtension($exeName) + '.pdb')
        if (Test-Path $pdb) { Copy-Item $pdb $stage }
    }

    $tools = Join-Path $stage 'Tools'
    if (-not (Test-Path $tools)) { New-Item -ItemType Directory -Force -Path $tools | Out-Null }
    foreach ($p in $plugins) {
        $src = Join-Path $pluginDir $p
        if (Test-Path $src) { Copy-Item $src $tools }
        else { Write-Warning "Plugin missing (not packaged): $src" }
    }

    # The MCP server guide sits next to bluemsx-mcp.exe; its language links follow the new names.
    foreach ($lang in @('', '.ja')) {
        $text = Get-Content -Raw -Encoding UTF8 (Join-Path $repo "blueMSX/McpServer/README$lang.md")
        $text = $text.Replace('(README.ja.md)', '(bluemsx-mcp.ja.md)').Replace('(README.md)', '(bluemsx-mcp.md)')
        [IO.File]::WriteAllText((Join-Path $tools "bluemsx-mcp$lang.md"), $text)
    }

    # The MSX-side BIOS dumper; named one by one so stray test files never ship.
    $dumper = Join-Path $tools 'BIOSDUMP'
    New-Item -ItemType Directory -Force -Path $dumper | Out-Null
    foreach ($f in @('BIOSDUMP.COM', 'BIOSDUMP.ASM', 'README.txt', 'README.ja.txt', 'build.ps1', 'join.ps1', 'join.bat')) {
        Copy-Item (Join-Path $repo "scripts/BIOSDUMP/$f") $dumper
    }

    $outDir = Split-Path -Parent $OutZip
    if ($outDir -and -not (Test-Path $outDir)) { New-Item -ItemType Directory -Force -Path $outDir | Out-Null }
    if (Test-Path $OutZip) { Remove-Item $OutZip -Force }
    Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $OutZip
    Write-Host "Created $OutZip"
}
finally {
    Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue
}
