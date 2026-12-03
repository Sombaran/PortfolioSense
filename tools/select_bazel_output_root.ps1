param(
    [Parameter(Mandatory = $true)]
    [string]$ProjectRoot,
    [Parameter(Mandatory = $true)]
    [string]$OutputDirectory
)

$ErrorActionPreference = 'Stop'
$ProjectRoot = [IO.Path]::GetFullPath($ProjectRoot)
if (-not [IO.Path]::IsPathRooted($OutputDirectory)) {
    $OutputDirectory = Join-Path $ProjectRoot $OutputDirectory
}
$target = [IO.Path]::GetFullPath((Join-Path $OutputDirectory 'portfolio_health.exe'))
$running = @(
    Get-Process -Name 'portfolio_health' -ErrorAction SilentlyContinue |
        Where-Object {
            $_.Path -and
            [string]::Equals(
                [IO.Path]::GetFullPath($_.Path),
                $target,
                [StringComparison]::OrdinalIgnoreCase
            )
        }
)

if (-not $running) {
    exit 0
}

$cacheRoot = $env:LOCALAPPDATA
if ([string]::IsNullOrWhiteSpace($cacheRoot)) {
    $cacheRoot = $env:TEMP
}
if ([string]::IsNullOrWhiteSpace($cacheRoot)) {
    throw 'Neither LOCALAPPDATA nor TEMP is available for an isolated Bazel output root.'
}

$outputRoot = Join-Path $cacheRoot (
    'PortfolioSense\bazel-locked-output-' + [Guid]::NewGuid().ToString('N')
)
[void][IO.Directory]::CreateDirectory($outputRoot)
Write-Output $outputRoot
