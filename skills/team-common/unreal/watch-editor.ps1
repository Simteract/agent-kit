# watch-editor.ps1 -- Kills the editor when it crashes, so the crash dialog does not block automation.
#
# A crashed editor stays alive behind a modal error box until a person clicks it.
# The script polls Saved/Crashes. When a new fatal crash folder appears, it kills UnrealEditor and exits with code 3.
# An ensure is not fatal, so the script ignores it.
# The script exits with code 0 when the editor exits normally, and with code 2 after -TimeoutSeconds.
#
# Examples:
#   .\watch-editor.ps1
#   .\watch-editor.ps1 -TimeoutSeconds 7200

[CmdletBinding()]
param(
    # The .uproject file. The default is the only .uproject in the current folder or one level below.
    [string]$Project = "",
    [int]$TimeoutSeconds = 3600,

    [int]$PollSeconds = 5
)

$ErrorActionPreference = "Stop"

# Returns the .uproject path from -Project, or the only .uproject in the current folder or one level below.
function Resolve-ProjectFile {
    if ($Project) {
        return (Resolve-Path $Project).Path
    }
    $Found = @(Get-ChildItem -Path . -Filter *.uproject -File -Depth 1)
    if ($Found.Count -ne 1) {
        throw "Pass -Project <path to .uproject>. Found $($Found.Count) .uproject files under $(Get-Location)."
    }
    return $Found[0].FullName
}

$ProjectFile = Resolve-ProjectFile
$EditorTarget = [IO.Path]::GetFileNameWithoutExtension($ProjectFile) + "Editor"

$CrashRoot = Join-Path (Split-Path $ProjectFile) "Saved\Crashes"

# Returns $false for an ensure. An ensure also writes a crash folder, but the editor keeps running.
# A folder without CrashContext.runtime-xml counts as fatal after 30 s. Some shutdown crashes never write the file.
function Test-FatalCrash($Folder) {
    $Context = Join-Path $Folder.FullName "CrashContext.runtime-xml"
    if (-not (Test-Path $Context)) {
        return ((Get-Date) - $Folder.CreationTime).TotalSeconds -gt 30
    }
    return -not (Select-String -Path $Context -Pattern "<IsEnsure>true</IsEnsure>" -Quiet)
}

$StartTime = Get-Date
$Deadline = $StartTime.AddSeconds($TimeoutSeconds)

while ((Get-Date) -lt $Deadline) {
    if (-not (Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue)) {
        Write-Host "The editor is not running."
        exit 0
    }

    $Crash = Get-ChildItem $CrashRoot -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.CreationTime -gt $StartTime -and (Test-FatalCrash $_) } |
        Sort-Object CreationTime -Descending | Select-Object -First 1
    if ($Crash) {
        Write-Host "The editor crashed. Crash folder: $($Crash.FullName)" -ForegroundColor Red
        Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue | Stop-Process -Force
        exit 3
    }

    Start-Sleep -Seconds $PollSeconds
}

Write-Host "The watch ended after $TimeoutSeconds s. The editor is still running." -ForegroundColor Yellow
exit 2
