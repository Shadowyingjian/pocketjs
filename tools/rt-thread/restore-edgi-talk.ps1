[CmdletBinding()]
param(
    [string]$BspRoot = (Join-Path $PSScriptRoot '..\..\.pocket-build\bsp\sdk-bsp-psoc_e84-edgi-talk'),
    [switch]$Build
)

$ErrorActionPreference = 'Stop'
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$BspCommit = '6cc6f6ff2b78243e5caf7def36fdf4371ecdb6e7'
$BspUrl = 'https://github.com/RT-Thread-Studio/sdk-bsp-psoc_e84-edgi-talk.git'
$ProjectRoot = Join-Path $BspRoot 'projects\Edgi_Talk_M55_LVGL'
$PocketRoot = Join-Path $RepoRoot 'platforms\rt-thread\edgi-talk'
$AppRoot = Join-Path $ProjectRoot 'applications\pocketjs'

if (-not (Test-Path (Join-Path $BspRoot '.git'))) {
    $parent = Split-Path $BspRoot -Parent
    New-Item -ItemType Directory -Force $parent | Out-Null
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

$bundle = Join-Path $PocketRoot 'artifacts\edgi-talk-demo.pkb'
if (-not (Test-Path $bundle)) {
    throw "Missing tracked bundle artifact: $bundle"
}

$env:POCKETJS_BUNDLE = $bundle
$env:POCKETJS_ROOT = $RepoRoot
$env:POCKET_PROFILE_EXPORT_DIR = (Join-Path $PocketRoot 'include\pocket')
$env:POCKET_RUNTIME_ARCHIVE = (Join-Path $AppRoot 'libpocket_archive.a')
$env:POCKETJS_QUICKJS_SOURCE = (Join-Path $AppRoot 'quickjs')

Write-Host "BSP: $BspRoot"
Write-Host "BSP commit: $BspCommit"
Write-Host "Bundle: $bundle"
Write-Host 'PocketJS sources synchronized.'

if ($Build) {
    $gcc = 'D:\RT-ThreadStudio\platform\env_released\env\tools\gnu_gcc\arm_gcc\mingw\bin'
    $scons = 'D:\RT-ThreadStudio\platform\env_released\env\tools\Python27\Scripts\scons.bat'
    if (-not (Test-Path $scons)) {
        throw "SCons not found: $scons"
    }
    $env:RTT_EXEC_PATH = $gcc
    $env:PYTHONIOENCODING = 'utf-8'
    Push-Location $ProjectRoot
    try {
        & $scons -j4
        if ($LASTEXITCODE -ne 0) { throw "SCons failed with exit code $LASTEXITCODE" }
    } finally {
        Pop-Location
    }
}
