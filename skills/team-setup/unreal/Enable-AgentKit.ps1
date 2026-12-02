# Enable-AgentKit.ps1 - Prepares an Unreal Engine 5.8 project for agents.
#
# The script:
#   1. copies the AgentKitToolset plugin into <project>\Plugins,
#   2. enables the MCP server, the toolset registry and the useful stock toolsets in the .uproject,
#   3. turns on the MCP server auto start and blocks the Fab toolset in DefaultEditorPerProjectUserSettings.ini,
#   4. adds .claude/ to the version control ignore file (Plastic ignore.conf or .gitignore).
# Run it again at any time. It does not add an entry twice.
# Build the editor after it (team-common\unreal\build-editor.ps1).
#
# Example:
#   .\Enable-AgentKit.ps1 -Project D:\Games\MyGame\MyGame.uproject

[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [string]$Project,

    # Replaces an existing AgentKitToolset plugin folder in the project.
    [switch]$UpdatePlugin
)

$ErrorActionPreference = "Stop"

$ProjectFile = (Resolve-Path -LiteralPath $Project).Path
$ProjectDir = Split-Path $ProjectFile -Parent
$PluginSource = Join-Path $PSScriptRoot "Plugins\AgentKitToolset"
$PluginTarget = Join-Path $ProjectDir "Plugins\AgentKitToolset"
$Utf8NoBom = New-Object Text.UTF8Encoding $false

# The FabToolset can search and install Fab content with the user's account. Agents do not need it.
$BlockedToolsets = @("FabToolset")

# Stock UE 5.8 plugins the agents use, plus the kit plugin. See research/ue5-editor-mcp.md for the reasons.
$RequiredPlugins = @(
    "ModelContextProtocol",
    "ToolsetRegistry",
    "PythonScriptPlugin",
    "EditorToolset",
    "AutomationTestToolset",
    "LiveCodingToolset",
    "SlateInspectorToolset",
    "AgentKitToolset"
)

# Copies the kit plugin into the project. Keeps an existing copy unless -UpdatePlugin is set.
function Copy-KitPlugin {
    if ((Test-Path -LiteralPath $PluginTarget) -and -not $UpdatePlugin) {
        Write-Host "Plugin already in the project: $PluginTarget (use -UpdatePlugin to replace it)"
        return
    }
    if (Test-Path -LiteralPath $PluginTarget) {
        Remove-Item -LiteralPath $PluginTarget -Recurse -Force
    }
    New-Item -ItemType Directory -Force -Path (Split-Path $PluginTarget -Parent) | Out-Null
    Copy-Item -LiteralPath $PluginSource -Destination $PluginTarget -Recurse
    Write-Host "Copied AgentKitToolset into $PluginTarget"
}

# Adds each required plugin to the Plugins list of the .uproject with Enabled = true.
function Enable-ProjectPlugins {
    $Descriptor = Get-Content -LiteralPath $ProjectFile -Raw | ConvertFrom-Json
    $Plugins = [System.Collections.ArrayList]@()
    if ($Descriptor.PSObject.Properties.Name -contains "Plugins") {
        $Plugins.AddRange(@($Descriptor.Plugins))
    }
    $Added = @()
    foreach ($Name in $RequiredPlugins) {
        $Existing = $Plugins | Where-Object { $_.Name -eq $Name } | Select-Object -First 1
        if ($Existing) {
            $Existing.Enabled = $true
        }
        else {
            [void]$Plugins.Add([pscustomobject]@{ Name = $Name; Enabled = $true })
            $Added += $Name
        }
    }
    $Descriptor | Add-Member -NotePropertyName Plugins -NotePropertyValue $Plugins -Force
    [IO.File]::WriteAllText($ProjectFile, ($Descriptor | ConvertTo-Json -Depth 20), $Utf8NoBom)
    Write-Host ("Plugins enabled. Added: " + $(if ($Added) { $Added -join ", " } else { "none" }))
}

# Adds a key=value line under an ini section. Creates the section when it is missing.
function Add-IniValue([string]$Path, [string]$Section, [string]$Line) {
    $Lines = [System.Collections.Generic.List[string]]::new()
    if (Test-Path -LiteralPath $Path) {
        $Lines.AddRange([string[]](Get-Content -LiteralPath $Path))
    }
    $Header = "[$Section]"
    $Start = $Lines.IndexOf($Header)
    if ($Start -lt 0) {
        if ($Lines.Count -gt 0 -and $Lines[$Lines.Count - 1] -ne "") {
            $Lines.Add("")
        }
        $Lines.Add($Header)
        $Lines.Add($Line)
    }
    else {
        $End = $Start + 1
        while ($End -lt $Lines.Count -and -not $Lines[$End].StartsWith("[")) {
            if ($Lines[$End].Trim() -eq $Line) {
                return
            }
            $End++
        }
        $Lines.Insert($End, $Line)
    }
    [IO.File]::WriteAllLines($Path, $Lines, $Utf8NoBom)
}

# Turns on the MCP server auto start and writes the toolset block list.
function Set-EditorSettings {
    $Ini = Join-Path $ProjectDir "Config\DefaultEditorPerProjectUserSettings.ini"
    Add-IniValue $Ini "/Script/ModelContextProtocolEngine.ModelContextProtocolSettings" "bAutoStartServer=True"
    foreach ($Name in $BlockedToolsets) {
        Add-IniValue $Ini "/Script/ToolsetRegistry.ToolsetRegistrySettings" "+BlockedNames=$Name"
    }
    Write-Host "Editor settings written to $Ini"
}

# Adds .claude/ to ignore.conf (Plastic SCM) and .gitignore when they exist next to the project or one level up.
# A member session can write .claude\settings.local.json into the project, and that file must stay out of version control.
function Add-IgnoreEntries {
    $Candidates = @()
    foreach ($Dir in @($ProjectDir, (Split-Path $ProjectDir -Parent))) {
        foreach ($Name in @("ignore.conf", ".gitignore")) {
            $Path = Join-Path $Dir $Name
            if (Test-Path -LiteralPath $Path) {
                $Candidates += $Path
            }
        }
    }
    if (-not $Candidates) {
        Write-Host "No ignore.conf or .gitignore found. Add .claude/ to your version control ignore list by hand."
        return
    }
    foreach ($Path in $Candidates) {
        $Entry = if ($Path.EndsWith("ignore.conf")) { ".claude" } else { ".claude/" }
        $Existing = Get-Content -LiteralPath $Path
        if ($Existing -contains $Entry) {
            continue
        }
        Add-Content -LiteralPath $Path -Value $Entry
        Write-Host "Added $Entry to $Path"
    }
}

Copy-KitPlugin
Enable-ProjectPlugins
Set-EditorSettings
Add-IgnoreEntries
Write-Host "Done. Build the editor next: team-common\unreal\build-editor.ps1 -Project `"$ProjectFile`""
