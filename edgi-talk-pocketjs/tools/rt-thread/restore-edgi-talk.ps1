[CmdletBinding()]
param(
    [string]$BspRoot = (Join-Path $PSScriptRoot '..\..\.pocket-build\bsp\sdk-bsp-psoc_e84-edgi-talk'),
    [switch]$Build
)

$ErrorActionPreference = 'Stop'
$Root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$BspCommit = '6cc6f6ff2b78243e5caf7def36fdf4371ecdb6e7'
$BspUrl = 'https://github.com/RT-Thread-Studio/sdk-bsp-psoc_e84-edgi-talk.git'
$ProjectRoot = Join-Path $BspRoot 'projects\Edgi_Talk_M55_LVGL'
$PocketRoot = Join-Path $Root 'platforms\rt-thread\edgi-talk'
$AppRoot = Join-Path $ProjectRoot 'applications\pocketjs'

if (-not (Test-Path (Join-Path $BspRoot '.git'))) {
    New-Item -ItemType Directory -Force (Split-Path $BspRoot -Parent) | Out-Null
    git clone $BspUrl $BspRoot
}
git -C $BspRoot fetch --tags origin
git -C $BspRoot checkout --detach $BspCommit
New-Item -ItemType Directory -Force $AppRoot | Out-Null
Copy-Item (Join-Path $PocketRoot 'SConscript') (Join-Path $AppRoot 'SConscript') -Force
Copy-Item (Join-Path $PocketRoot 'include') (Join-Path $AppRoot 'include') -Recurse -Force
Copy-Item (Join-Path $PocketRoot 'quickjs') (Join-Path $AppRoot 'quickjs') -Recurse -Force
Copy-Item (Join-Path $PocketRoot 'src') (Join-Path $AppRoot 'src') -Recurse -Force
Copy-Item (Join-Path $PocketRoot 'libpocket_archive.a') (Join-Path $AppRoot 'libpocket_archive.a') -Force

$env:POCKETJS_BUNDLE = Join-Path $PocketRoot 'artifacts\edgi-talk-demo.pkb'
$env:POCKETJS_ROOT = $Root
$env:POCKET_PROFILE_EXPORT_DIR = Join-Path $PocketRoot 'include\pocket'
$env:POCKET_RUNTIME_ARCHIVE = Join-Path $AppRoot 'libpocket_archive.a'
$env:POCKETJS_QUICKJS_SOURCE = Join-Path $AppRoot 'quickjs'

if ($Build) {
    $env:RTT_EXEC_PATH = 'D:\RT-ThreadStudio\platform\env_released\env\tools\gnu_gcc\arm_gcc\mingw\bin'
    $env:PYTHONIOENCODING = 'utf-8'
    & 'D:\RT-ThreadStudio\platform\env_released\env\tools\Python27\Scripts\scons.bat' -j4 -C $ProjectRoot
    if ($LASTEXITCODE -ne 0) { throw "SCons failed: $LASTEXITCODE" }
}
