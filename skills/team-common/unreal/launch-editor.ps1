# launch-editor.ps1 -- Starts the editor with the MCP server on and waits until the server answers.
#
# The script returns when an MCP initialize request gets HTTP 200, so tools can be called at once.
# If an editor already answers on the port, the script starts nothing and returns.
# close-editor.ps1 is the matching shutdown script.
# If the editor crashes before the server answers, the script kills it and exits with code 3.
#
# Examples:
#   .\launch-editor.ps1
#   .\launch-editor.ps1 -NoWait
#   .\launch-editor.ps1 -Map /Game/Maps/SomeMap -ExtraArgs '-log'

[CmdletBinding()]
param(
    # The .uproject file. The default is the only .uproject in the current folder or one level below.
    [string]$Project = "",
    [int]$Port = 8000,

    # The first start after a build or a DDC wipe compiles shaders, so allow a long time.
    [int]$TimeoutSeconds = 900,

    # Returns right after the process starts.
    [switch]$NoWait,

    # Optional map to open instead of the project default.
    [string]$Map = "",

    [string]$ExtraArgs = "",

    # Optional. The engine folder. The default is the launcher install that matches EngineAssociation in the .uproject.
    [string]$EngineRoot = ""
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


# Returns the launcher install folder of the engine version in the .uproject EngineAssociation.
function Get-EngineRoot {
    $Association = (Get-Content $ProjectFile -Raw | ConvertFrom-Json).EngineAssociation
    $Installed = Get-Content (Join-Path $env:ProgramData "Epic\UnrealEngineLauncher\LauncherInstalled.dat") -Raw | ConvertFrom-Json
    $Install = $Installed.InstallationList | Where-Object { $_.AppName -eq "UE_$Association" } | Select-Object -First 1
    if (-not $Install) {
        throw "No launcher install of UE $Association. Pass -EngineRoot."
    }
    return $Install.InstallLocation
}

if (-not $EngineRoot) {
    $EngineRoot = Get-EngineRoot
}
$EditorExe = Join-Path $EngineRoot "Engine\Binaries\Win64\UnrealEditor.exe"
$McpUrl = "http://127.0.0.1:$Port/mcp"

# Returns $true when the MCP server at $McpUrl accepts an initialize request.
# Deletes the probe session again, so a long wait does not leave hundreds of open sessions.
function Test-McpServer {
    $Body = '{"jsonrpc":"2.0","id":"probe","method":"initialize","params":{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"launch-editor.ps1","version":"1.0"}}}'
    try {
        $Response = Invoke-WebRequest -Uri $McpUrl -Method Post -Body $Body -ContentType "application/json" `
            -Headers @{ "Accept" = "application/json, text/event-stream" } -UseBasicParsing -TimeoutSec 5
        $SessionId = $Response.Headers["Mcp-Session-Id"]
        if ($SessionId) {
            try {
                Invoke-WebRequest -Uri $McpUrl -Method Delete -Headers @{ "Mcp-Session-Id" = $SessionId } -UseBasicParsing -TimeoutSec 5 | Out-Null
            }
            catch {
            }
        }
        return $Response.StatusCode -eq 200
    }
    catch {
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

if (Test-McpServer) {
    Write-Host "An editor already answers at $McpUrl. Nothing started." -ForegroundColor Yellow
    exit 0
}

$Running = Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue
if ($Running) {
    Write-Warning ("UnrealEditor is running (PID {0}) but its MCP server does not answer at {1}." -f ($Running.Id -join ", "), $McpUrl)
    Write-Warning "It may still be loading, or it was started without -ModelContextProtocolStartServer."
}

$EditorArgs = @("`"$ProjectFile`"")
if ($Map) {
    $EditorArgs += $Map
}
$EditorArgs += @("-ModelContextProtocolStartServer", "-ModelContextProtocolPort=$Port")
if ($ExtraArgs) {
    $EditorArgs += $ExtraArgs
}

Write-Host "Starting $EditorExe $($EditorArgs -join ' ')"
$LaunchTime = Get-Date
$Process = Start-Process -FilePath $EditorExe -ArgumentList $EditorArgs -PassThru
Write-Host "Editor PID $($Process.Id)"

if ($NoWait) {
    exit 0
}

$Deadline = (Get-Date).AddSeconds($TimeoutSeconds)
while ((Get-Date) -lt $Deadline) {
    if ($Process.HasExited) {
        Write-Host "The editor exited with code $($Process.ExitCode) before the MCP server answered." -ForegroundColor Red
        exit 1
    }
    $Crash = Get-NewCrashFolder $LaunchTime
    if ($Crash) {
        Write-Host "The editor crashed during startup. Crash folder: $($Crash.FullName)" -ForegroundColor Red
        Write-Host "Killing the editor so the crash dialog does not block." -ForegroundColor Red
        Stop-Process -Id $Process.Id -Force -ErrorAction SilentlyContinue
        exit 3
    }
    if (Test-McpServer) {
        Write-Host "MCP server ready at $McpUrl" -ForegroundColor Green
        exit 0
    }
    Start-Sleep -Seconds 3
}

Write-Host "The MCP server did not answer within $TimeoutSeconds s. The editor is still running." -ForegroundColor Red
exit 2
