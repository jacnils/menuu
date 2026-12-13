






























[CmdletBinding()]
param(
    [string]$Msys2Root = $env:MSYS2_ROOT,
    [switch]$InstallMsys2,
    [switch]$InstallDeps,
    [switch]$Tests,
    [switch]$Gui,
    [switch]$NoInstaller,
    [switch]$Clean
)

$ErrorActionPreference = 'Stop'

if (-not $Msys2Root) { $Msys2Root = 'C:\msys64' }
$bash = Join-Path $Msys2Root 'usr\bin\bash.exe'

if (-not (Test-Path $bash)) {
    if (-not $InstallMsys2) {
        throw "MSYS2 was not found in $Msys2Root. Install it from https://www.msys2.org/, pass -Msys2Root if it is somewhere else, or pass -InstallMsys2 to have winget install it."
    }

    if (-not (Get-Command winget -ErrorAction SilentlyContinue)) {
        throw 'winget is not available, install MSYS2 from https://www.msys2.org/ instead.'
    }

    Write-Host '==> Installing MSYS2'
    winget install --id MSYS2.MSYS2 --exact --accept-package-agreements --accept-source-agreements
    if (-not (Test-Path $bash)) {
        throw "MSYS2 was installed, but not into $Msys2Root. Run again with -Msys2Root pointing at it."
    }


    Write-Host '==> Updating MSYS2 (twice, as MSYS2 asks)'
    $env:MSYSTEM = 'UCRT64'
    & $bash -lc 'pacman -Syu --noconfirm'
    & $bash -lc 'pacman -Syu --noconfirm'
    $InstallDeps = $true
}

$repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$repoUnix = (& (Join-Path $Msys2Root 'usr\bin\cygpath.exe') -u $repo).Trim()

$options = @()
if ($InstallDeps) { $options += '--install-deps' }
if ($Tests)       { $options += '--tests' }
if ($Gui)         { $options += '--gui' }
if ($NoInstaller) { $options += '--no-installer' }
if ($Clean)       { $options += '--clean' }


$env:MSYSTEM = 'UCRT64'
$env:CHERE_INVOKING = '1'

& $bash -lc "cd '$repoUnix' && ./scripts/windows/build-installer.sh $($options -join ' ')"
if ($LASTEXITCODE -ne 0) {
    throw "The build failed (exit code $LASTEXITCODE), see above."
}

Write-Host ''
Write-Host "Done. The installer and the zip are in $(Join-Path $repo 'dist')"
