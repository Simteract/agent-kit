# close-editor.ps1 -- Closes the editor: first through the MCP QuitEditor tool, then by killing the process.
#
# QuitEditor is in AgentKitToolset.PlaySessionToolset, because UE 5.8 has no such tool.
# The MCP request is a normal File > Exit. If an asset has unsaved changes, the editor shows a save dialog.
# The script waits -TimeoutSeconds for the process to end, so a person can answer that dialog.
# After the timeout, the script kills every UnrealEditor process. Unsaved changes are then lost.
# -SkipSavePrompt asks the editor to exit at once and discard unsaved changes.
# If the editor crashes while it closes, the script kills it at once and exits with code 3.
#
# Examples:
#   .\close-editor.ps1
#   .\close-editor.ps1 -SkipSavePrompt
#   .\close-editor.ps1 -TimeoutSeconds 120
#   .\close-editor.ps1 -NoKill

[CmdletBinding()]
param(
    # The .uproject file. The default is the only .uproject in the current folder or one level below.
    [string]$Project = "",
    [int]$Port = 8000,

    [int]$TimeoutSeconds = 60,

    [switch]$SkipSavePrompt,

    # Never kills the process. Exits with code 2 if the editor is still running after the timeout.
    [switch]$NoKill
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

$McpUrl = "http://127.0.0.1:$Port/mcp"
$McpHeaders = @{ "Accept" = "application/json, text/event-stream"; "MCP-Protocol-Version" = "2025-06-18" }

# Sends 1 JSON-RPC message to the editor MCP server and returns the web response.
function Send-McpMessage([string]$Body, [string]$SessionId) {
    $Headers = $McpHeaders.Clone()
    if ($SessionId) {
        $Headers["Mcp-Session-Id"] = $SessionId
    }
    return Invoke-WebRequest -Uri $McpUrl -Method Post -Body $Body -ContentType "application/json" `
        -Headers $Headers -UseBasicParsing -TimeoutSec 15
}

# Returns $true when the editor accepted the QuitEditor call.
function Request-McpQuit {
    try {
        $Init = Send-McpMessage '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"close-editor.ps1","version":"1.0"}}}' ""
        $SessionId = $Init.Headers["Mcp-Session-Id"]
        Send-McpMessage '{"jsonrpc":"2.0","method":"notifications/initialized"}' $SessionId | Out-Null

        $SkipValue = if ($SkipSavePrompt) { "true" } else { "false" }
        $CallBody = '{"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"call_tool","arguments":{"toolset_name":"AgentKitToolset.PlaySessionToolset","tool_name":"QuitEditor","arguments":{"bSkipSavePrompt":' + $SkipValue + '}}}}'
        $Reply = Send-McpMessage $CallBody $SessionId
        if ($Reply.Content -match '"isError"\s*:\s*true') {
            Write-Warning "The editor returned an error for QuitEditor: $($Reply.Content)"
            return $false
        }
        return $true
    }
    catch {
        Write-Warning "MCP quit request failed: $($_.Exception.Message)"
        return $false
    }
}

# Returns the newest crash folder created after $Since, or $null.
# A crashed editor keeps its process alive behind a modal error box, so a new crash folder is the only quick signal.
function Get-NewCrashFolder([datetime]$Since) {
    $CrashRoot = Join-Path (Split-Path $ProjectFile) "Saved\Crashes"
    return Get-ChildItem $CrashRoot -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.CreationTime -gt $Since -and (Test-FatalCrash $_) } |
        Sort-Object CreationTime -Descending | Select-Object -First 1
}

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
$Editors = Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue
if (-not $Editors) {
    Write-Host "No UnrealEditor process is running."
    exit 0
}

if (Request-McpQuit) {
    Write-Host "QuitEditor accepted. Waiting up to $TimeoutSeconds s for the editor to exit."
}
else {
    Write-Host "The MCP server did not take the quit request."
}

$Deadline = (Get-Date).AddSeconds($TimeoutSeconds)
while ((Get-Date) -lt $Deadline) {
    if (-not (Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue)) {
        Write-Host "The editor exited." -ForegroundColor Green
        exit 0
    }
    $Crash = Get-NewCrashFolder $StartTime
    if ($Crash) {
        Write-Host "The editor crashed during shutdown. Crash folder: $($Crash.FullName)" -ForegroundColor Yellow
        Write-Host "Killing the editor so the crash dialog does not block." -ForegroundColor Yellow
        Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue | Stop-Process -Force
        exit 3
    }
    Start-Sleep -Seconds 1
}

if ($NoKill) {
    Write-Host "The editor is still running after $TimeoutSeconds s. -NoKill is set, so it stays open." -ForegroundColor Yellow
    exit 2
}

$Remaining = Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue
Write-Host ("Killing UnrealEditor (PID {0})." -f ($Remaining.Id -join ", ")) -ForegroundColor Yellow
$Remaining | Stop-Process -Force
$Remaining | Wait-Process -Timeout 30 -ErrorAction SilentlyContinue
Write-Host "The editor was killed."
exit 0
