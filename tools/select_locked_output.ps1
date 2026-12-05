param(
    [Parameter(Mandatory = $true)]
    [string]$ProjectRoot,
    [Parameter(Mandatory = $true)]
    [string]$OutputDirectory,
    [Parameter(Mandatory = $true)]
    [string]$LockedOutputDirectory
)

$ErrorActionPreference = 'Stop'
$ProjectRoot = [IO.Path]::GetFullPath($ProjectRoot)
$OutputDirectoryArgument = $OutputDirectory
$LockedOutputDirectoryArgument = $LockedOutputDirectory
if (-not [IO.Path]::IsPathRooted($OutputDirectory)) {
    $OutputDirectory = Join-Path $ProjectRoot $OutputDirectory
}
if (-not [IO.Path]::IsPathRooted($LockedOutputDirectory)) {
    $LockedOutputDirectory = Join-Path $ProjectRoot $LockedOutputDirectory
}

$target = [IO.Path]::GetFullPath((Join-Path $OutputDirectory 'portfolio_health.exe'))
$library = [IO.Path]::GetFullPath((Join-Path $OutputDirectory 'libportfolio_health_core.dll'))
$running = @(
    Get-Process -Name 'portfolio_health' -ErrorAction SilentlyContinue |
        Where-Object {
            $_.Path -and
            (
                [string]::Equals([IO.Path]::GetFullPath($_.Path), $target, [StringComparison]::OrdinalIgnoreCase) -or
                [string]::Equals([IO.Path]::GetFullPath($_.Path), $library, [StringComparison]::OrdinalIgnoreCase)
            )
        }
)

if ($running) {
    if ([IO.Path]::IsPathRooted($LockedOutputDirectoryArgument)) {
        Write-Output ([IO.Path]::GetFullPath($LockedOutputDirectoryArgument))
    }
    else {
        Write-Output $LockedOutputDirectoryArgument
    }
}
else {
    if ([IO.Path]::IsPathRooted($OutputDirectoryArgument)) {
        Write-Output ([IO.Path]::GetFullPath($OutputDirectoryArgument))
    }
    else {
        Write-Output $OutputDirectoryArgument
    }
}
