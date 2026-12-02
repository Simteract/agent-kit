# uninstall.ps1 - Removes the agent team kit skills that install.ps1 copied.
#
# The script removes only the files listed in install-manifest.json.
# It keeps a file that the user changed after the install and lists it.
# Projects, vaults and the MCP configuration stay as they are.

[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"

$TargetRoot = Join-Path $env:USERPROFILE ".claude\skills"
$ManifestPath = Join-Path $TargetRoot "team-common\install-manifest.json"

if (-not (Test-Path -LiteralPath $ManifestPath)) {
    Write-Host "The agent team kit is not installed (no $ManifestPath)."
    exit 0
}

$Manifest = Get-Content -LiteralPath $ManifestPath -Raw | ConvertFrom-Json
$Kept = @()
foreach ($Property in $Manifest.files.PSObject.Properties) {
    $Path = Join-Path $TargetRoot $Property.Name
    if (-not (Test-Path -LiteralPath $Path)) {
        continue
    }
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash.ToLowerInvariant() -eq $Property.Value) {
        Remove-Item -LiteralPath $Path
    }
    else {
        $Kept += $Property.Name
    }
}
Remove-Item -LiteralPath $ManifestPath

$SkillFolders = $Manifest.files.PSObject.Properties.Name | ForEach-Object { ($_ -split '[\\/]')[0] } | Sort-Object -Unique
foreach ($Folder in $SkillFolders) {
    $Root = Join-Path $TargetRoot $Folder
    if (-not (Test-Path -LiteralPath $Root)) {
        continue
    }
    Get-ChildItem -LiteralPath $Root -Recurse -Directory | Sort-Object { $_.FullName.Length } -Descending |
        Where-Object { -not (Get-ChildItem -LiteralPath $_.FullName -Force) } | Remove-Item
    if (-not (Get-ChildItem -LiteralPath $Root -Force)) {
        Remove-Item -LiteralPath $Root
    }
}

Write-Host "Agent team kit $($Manifest.version) removed."
if ($Kept.Count -gt 0) {
    Write-Host "Kept these files, because you changed them:"
    $Kept | ForEach-Object { Write-Host "  $_" }
}
