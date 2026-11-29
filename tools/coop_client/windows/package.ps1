# Builds the portable co-op test package folder from a finished MSVC build.
# Run from the repository root after the build and the tests.
param(
    [string]$Out = "coop-package",
    [string]$TestSummary = "coop-test-summary.txt"
)
$ErrorActionPreference = "Stop"

if (Test-Path $Out) { Remove-Item -Recurse -Force $Out }
New-Item -ItemType Directory $Out | Out-Null

Copy-Item cataclysm-tiles.exe $Out
Copy-Item coop_net_selftest.exe $Out

# SDL_mixer links mpg123 dynamically (LGPL): ship the DLLs and their licence,
# found the same way as build-scripts/windist.ps1.
$roots = @('.', 'msvc-full-features', 'msvc-full-features\vcpkg_installed')
$patterns = @('mpg123*.dll', 'libmpg123*.dll', 'out123*.dll', 'libout123*.dll', 'syn123*.dll', 'libsyn123*.dll')
$staged = @{}
foreach ($root in $roots) {
    if (-not (Test-Path $root)) { continue }
    foreach ($pattern in $patterns) {
        foreach ($dll in (Get-ChildItem -Path $root -Filter $pattern -Recurse -ErrorAction SilentlyContinue)) {
            if (-not $staged.ContainsKey($dll.Name)) {
                Copy-Item $dll.FullName $Out
                $staged[$dll.Name] = $true
            }
        }
    }
}
if ($staged.Count -gt 0) {
    $copyright = Get-ChildItem -Path 'msvc-full-features\vcpkg_installed' -Recurse -Filter 'copyright' -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -match '[\\/]mpg123[\\/]copyright$' } | Select-Object -First 1
    if (-not $copyright) { throw "mpg123 DLL staged without its copyright file." }
    Copy-Item $copyright.FullName (Join-Path $Out 'LICENSE-mpg123.txt')
}
Write-Output ("Runtime DLLs staged: " + (($staged.Keys | Sort-Object) -join ', '))

foreach ($extra in @('data', 'gfx')) {
    Copy-Item -Recurse $extra $Out
}
# Never ship generated JSON caches. The game writes Flexbuffer caches to
# data\cache (and cache\ at the root) named after each source file's
# modification time in milliseconds; running the tests before packaging
# creates them. After download and extraction the JSON files get other
# modification times (ZIP keeps 2-second local times, extractors set their
# own), so every cached entry would be "stale" and the game reports each one
# from load_flexbuffer_if_not_stale. Without them the game builds a fresh,
# correct cache on the first start.
foreach ($generated in @((Join-Path $Out 'data\cache'), (Join-Path $Out 'cache'))) {
    if (Test-Path $generated) {
        Remove-Item -Recurse -Force $generated
        Write-Output "Removed generated cache folder from the package: $generated"
    }
}
$leftover = @(Get-ChildItem $Out -Recurse -Filter '*.fb' -File)
if ($leftover.Count -gt 0) {
    throw ("Generated .fb cache files in the package: " + (($leftover | Select-Object -First 5 | ForEach-Object FullName) -join ', '))
}
foreach ($extra in @('LICENSE.txt', 'LICENSE-OFL-Terminus-Font.txt', 'README.md')) {
    if (Test-Path $extra) { Copy-Item $extra $Out }
}

# Launch scripts and instructions, with Windows line endings.
foreach ($file in (Get-ChildItem 'tools\coop_client\windows' -File | Where-Object { $_.Extension -in '.bat', '.txt' })) {
    $text = [System.IO.File]::ReadAllText($file.FullName) -replace "`r?`n", "`r`n"
    [System.IO.File]::WriteAllText((Join-Path $Out $file.Name), $text, (New-Object System.Text.ASCIIEncoding))
}

$info = @(
    "CDDA co-op prototype - Windows test package",
    "Commit:  $env:GITHUB_SHA",
    "Branch:  $env:GITHUB_REF_NAME",
    "Run:     $env:GITHUB_SERVER_URL/$env:GITHUB_REPOSITORY/actions/runs/$env:GITHUB_RUN_ID",
    "Built:   $((Get-Date).ToUniversalTime().ToString('yyyy-MM-dd HH:mm')) UTC on $([System.Environment]::OSVersion.VersionString)",
    "",
    "Tests that passed on Windows before this package was made:"
)
if (Test-Path $TestSummary) { $info += Get-Content $TestSummary }
[System.IO.File]::WriteAllText((Join-Path $Out 'BUILD-INFO.txt'), (($info -join "`r`n") + "`r`n"))

$size = (Get-ChildItem $Out -Recurse | Measure-Object -Property Length -Sum).Sum / 1MB
Write-Output ("Package folder {0}: {1:N0} MB" -f $Out, $size)
