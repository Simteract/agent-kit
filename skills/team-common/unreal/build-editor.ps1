# build-editor.ps1 -- Builds the <Project>Editor target for Win64.
#
# Same command as building the editor target in Visual Studio. Close the editor first: the linker
# cannot replace DLLs that a running editor holds open. Use Live Coding for small changes instead.
#
# Examples:
#   .\build-editor.ps1                          # Development
#   .\build-editor.ps1 -Configuration DebugGame
#   .\build-editor.ps1 -LogFile C:\Temp\build.log
#   .\build-editor.ps1 -Clean

[CmdletBinding()]
param(
    # The .uproject file. The default is the only .uproject in the current folder or one level below.
    [string]$Project = "",
    [ValidateSet("Debug", "DebugGame", "Development")]
    [string]$Configuration = "Development",

    # Optional. Gets a copy of the full build output.
    [string]$LogFile = "",

    # Cleans the target first, like Rebuild in Visual Studio. Use it after a plugin update.
    [switch]$Clean,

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
$BatchName = if ($Clean) { "Rebuild.bat" } else { "Build.bat" }
$BuildBat = Join-Path $EngineRoot "Engine\Build\BatchFiles\$BatchName"

if (Get-Process -Name "UnrealEditor" -ErrorAction SilentlyContinue) {
    Write-Warning "UnrealEditor is running. The link step fails if it holds the DLLs. Run close-editor.ps1 first."
}

Write-Host "Building $EditorTarget Win64 $Configuration with $BatchName"
$BuildArgs = @($EditorTarget, "Win64", $Configuration, "-Project=`"$ProjectFile`"", "-WaitMutex")

$StartTime = Get-Date
if ($LogFile) {
    & $BuildBat @BuildArgs 2>&1 | Tee-Object -FilePath $LogFile
}
else {
    & $BuildBat @BuildArgs
}
$ExitCode = $LASTEXITCODE
$Elapsed = (Get-Date) - $StartTime

if ($ExitCode -ne 0) {
    Write-Host ("Build FAILED with exit code {0} after {1:hh\:mm\:ss}" -f $ExitCode, $Elapsed) -ForegroundColor Red
    exit $ExitCode
}
Write-Host ("Build succeeded after {0:hh\:mm\:ss}" -f $Elapsed) -ForegroundColor Green
