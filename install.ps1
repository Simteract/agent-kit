# install.ps1 - Copies the agent team kit skills into the Claude Code user skills folder.
#
# The script copies every folder in skills\ to %USERPROFILE%\.claude\skills\.
# It writes install-manifest.json with the checksum of each copied file.
# On a reinstall it compares the checksums, so it can warn before it overwrites a file that the user changed.
# It never changes a project, settings.json or the MCP configuration.
#
# Examples:
#   .\install.ps1
#   .\install.ps1 -Force

[CmdletBinding()]
param(
    # Overwrites changed files without a question.
    [switch]$Force
)

$ErrorActionPreference = "Stop"

$KitRoot = $PSScriptRoot
$SourceRoot = Join-Path $KitRoot "skills"
$TargetRoot = Join-Path $env:USERPROFILE ".claude\skills"
$ManifestPath = Join-Path $TargetRoot "team-common\install-manifest.json"
$KitVersion = (Get-Content (Join-Path $KitRoot "VERSION") -Raw).Trim()

# Returns the SHA-256 hash of a file as a lowercase hex string.
function Get-FileChecksum([string]$Path) {
    return (Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash.ToLowerInvariant()
}

# Returns the file map of the previous install (relative path -> checksum), or an empty map.
function Read-PreviousManifest {
    $Files = @{}
    if (Test-Path -LiteralPath $ManifestPath) {
        $Manifest = Get-Content -LiteralPath $ManifestPath -Raw | ConvertFrom-Json
        foreach ($Property in $Manifest.files.PSObject.Properties) {
            $Files[$Property.Name] = $Property.Value
        }
    }
    return $Files
}

$Previous = Read-PreviousManifest
$SourceFiles = Get-ChildItem -LiteralPath $SourceRoot -Recurse -File
$Conflicts = @()
foreach ($File in $SourceFiles) {
    $Relative = $File.FullName.Substring($SourceRoot.Length + 1)
    $Target = Join-Path $TargetRoot $Relative
    if (-not (Test-Path -LiteralPath $Target)) {
        continue
    }
    $Current = Get-FileChecksum $Target
    if ($Previous.ContainsKey($Relative)) {
        if ($Current -ne $Previous[$Relative] -and $Current -ne (Get-FileChecksum $File.FullName)) {
            $Conflicts += "changed by you: $Relative"
        }
    }
    elseif ($Current -ne (Get-FileChecksum $File.FullName)) {
        $Conflicts += "not from this kit: $Relative"
    }
}

if ($Conflicts.Count -gt 0 -and -not $Force) {
    Write-Host "These files in $TargetRoot will be overwritten:"
    $Conflicts | ForEach-Object { Write-Host "  $_" }
    $Answer = Read-Host "Overwrite them? Type y for yes"
    if ($Answer -ne "y") {
        Write-Host "Nothing was installed."
        exit 1
    }
}

$NewFiles = [ordered]@{}
foreach ($File in $SourceFiles) {
    $Relative = $File.FullName.Substring($SourceRoot.Length + 1)
    $Target = Join-Path $TargetRoot $Relative
    New-Item -ItemType Directory -Force -Path (Split-Path $Target -Parent) | Out-Null
    Copy-Item -LiteralPath $File.FullName -Destination $Target -Force
    Unblock-File -LiteralPath $Target
    $NewFiles[$Relative] = Get-FileChecksum $Target
}

foreach ($Relative in $Previous.Keys) {
    if ($NewFiles.Contains($Relative)) {
        continue
    }
    $Old = Join-Path $TargetRoot $Relative
    if ((Test-Path -LiteralPath $Old) -and (Get-FileChecksum $Old) -eq $Previous[$Relative]) {
        Remove-Item -LiteralPath $Old
    }
}

$Manifest = [ordered]@{ version = $KitVersion; installedAt = (Get-Date).ToString("s"); files = $NewFiles }
[IO.File]::WriteAllText($ManifestPath, ($Manifest | ConvertTo-Json -Depth 4), (New-Object Text.UTF8Encoding $false))

$SkillNames = (Get-ChildItem -LiteralPath $SourceRoot -Directory).Name -join ", "
Write-Host "Agent team kit $KitVersion installed: $SkillNames"
Write-Host "Next: open the Claude desktop app, go to the Code tab, and type /team-setup"
