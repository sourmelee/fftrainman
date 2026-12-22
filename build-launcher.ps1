<#
.SYNOPSIS
Build the Windows game and package its standalone launcher.
.EXAMPLE
.\build-launcher.ps1 -Python .\.venv\Scripts\python.exe
.EXAMPLE
.\build-launcher.ps1 -GameOnly
#>
[CmdletBinding()]
param(
    [string]$Python = 'python',
    # FFOracle checkout; default ../FFOracle, or ../Python (its name before 2026-12-22).
    [string]$OracleRoot = $(if ($env:FFORACLE_ROOT) { $env:FFORACLE_ROOT }
        elseif (Test-Path (Join-Path $PSScriptRoot '../FFOracle/ffd')) { Join-Path $PSScriptRoot '../FFOracle' }
        elseif (Test-Path (Join-Path $PSScriptRoot '../Python/ffd')) { Join-Path $PSScriptRoot '../Python' }
        else { Join-Path $PSScriptRoot '../FFOracle' }),
    [string]$Output = (Join-Path $PSScriptRoot 'build/portable-launcher'),
    [switch]$GameOnly
)

$ErrorActionPreference = 'Stop'
$Output = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
$launcherName = 'FFSeraphLauncher.exe'
$converterName = 'FFOracleConverter.exe'
$gameName = 'FFSeraphGame.exe'

function Assert-PortableBinariesClosed([string[]]$Names) {
    $running = Get-Process -Name $Names -ErrorAction SilentlyContinue |
        Where-Object { $_.Path -and (Split-Path -Parent $_.Path) -eq $Output }
    if ($running) {
        throw "Close the running FFSeraph programs in $Output before updating them."
    }
}

if ($GameOnly) {
    foreach ($name in $launcherName, $converterName) {
        if (-not (Test-Path -LiteralPath (Join-Path $Output $name) -PathType Leaf)) {
            throw "$name is missing from $Output. Run the full build first."
        }
    }
} else {
    $pythonCommand = Get-Command $Python -CommandType Application -ErrorAction SilentlyContinue |
        Select-Object -First 1
    if (-not $pythonCommand) {
        throw 'Python was not found. Pass -Python with the build environment executable. See launcher/README.md.'
    }
    $Python = $pythonCommand.Source
    & $Python -c 'import sys, tkinter, PIL, numpy, PyInstaller; sys.exit(not (sys.version_info >= (3, 11) and PyInstaller.__version__ == sys.argv[1]))' '6.16.0'
    if ($LASTEXITCODE -ne 0) {
        throw 'Use Python 3.11 or later with Tk, Pillow, NumPy and PyInstaller 6.16.0. See launcher/README.md.'
    }
    $OracleRoot = (Resolve-Path -LiteralPath $OracleRoot).ProviderPath
    $recipeSource = Join-Path $PSScriptRoot 'launcher/recipe-source.json'
    $pin = (Get-Content -Raw -LiteralPath $recipeSource | ConvertFrom-Json).commit
}

& (Join-Path $PSScriptRoot 'build-narration.ps1')
$buildRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot 'build')).ProviderPath
$game = Join-Path $buildRoot 'Release/ffseraph_narration.exe'

if ($GameOnly) {
    Assert-PortableBinariesClosed 'FFSeraphGame'
    Copy-Item -LiteralPath $game -Destination (Join-Path $Output $gameName)
} else {
    $work = Join-Path $buildRoot ('launcher-package-' + [guid]::NewGuid().ToString('N'))
    $oracle = Join-Path $work 'oracle'
    $archive = Join-Path $work 'oracle.zip'
    $staging = Join-Path $work 'dist'
    New-Item -ItemType Directory -Path $work | Out-Null
    try {
        & git -C $OracleRoot archive --format=zip --output=$archive $pin ffd data
        if ($LASTEXITCODE -ne 0) { throw "FFOracle commit $pin is required." }
        Expand-Archive -LiteralPath $archive -DestinationPath $oracle
        $shared = @('--noconfirm', '--onefile', '--distpath', $staging,
                    '--workpath', (Join-Path $work 'build'), '--specpath', $work)
        & $Python -m PyInstaller @shared --windowed --name FFSeraphLauncher (Join-Path $PSScriptRoot 'launcher/ffseraph_launcher.py')
        if ($LASTEXITCODE -ne 0) { throw 'FFSeraphLauncher packaging failed.' }
        $converter = @('--console', '--name', 'FFOracleConverter', '--paths', $oracle, '--collect-all', 'PIL',
                       '--add-data', "$($recipeSource):.",
                       '--add-data', "$(Join-Path $oracle 'data'):data",
                       '--add-data', "$(Join-Path $oracle 'ffd/sprites/mappings'):ffd/sprites/mappings",
                       (Join-Path $PSScriptRoot 'launcher/asset_converter.py'))
        & $Python -m PyInstaller @shared @converter
        if ($LASTEXITCODE -ne 0) { throw 'FFOracleConverter packaging failed.' }
        Copy-Item -LiteralPath $game -Destination (Join-Path $staging $gameName)
        $binaries = @($launcherName, $converterName, $gameName) | ForEach-Object { Join-Path $staging $_ }
        Assert-PortableBinariesClosed 'FFSeraphLauncher','FFOracleConverter','FFSeraphGame'
        New-Item -ItemType Directory -Path $Output -Force | Out-Null
        Copy-Item -LiteralPath $binaries -Destination $Output
    } finally {
        $resolvedWork = (Resolve-Path -LiteralPath $work).ProviderPath
        if ($resolvedWork -eq $work -and [IO.Path]::GetDirectoryName($resolvedWork) -eq $buildRoot) {
            Remove-Item -LiteralPath $resolvedWork -Recurse -Force -ErrorAction Continue
        }
    }
}
Write-Host "Open $(Join-Path $Output $launcherName) to play."
