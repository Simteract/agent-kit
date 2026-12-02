# Set-TeamSettings.ps1 - Writes the team session settings into <project>\.claude\settings.local.json.
#
# Claude Code reads this file in every session that starts in the project folder: the lead, the members and their subagents.
# The script sets autoCompactWindow: the context size in tokens at which Claude compacts the conversation.
# A top-level value in this file also replaces the per-model values from the user settings.
# The script keeps all other keys in the file. Run it again at any time.
# Enable-AgentKit.ps1 adds .claude/ to the version control ignore list, so this file stays local.
#
# Example:
#   .\Set-TeamSettings.ps1 -ProjectDir D:\Games\MyGame -AutoCompactWindow 400000

[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [string]$ProjectDir,

    # Claude Code accepts 100000 to 1000000.
    [ValidateRange(100000, 1000000)]
    [int]$AutoCompactWindow = 400000
)

$ErrorActionPreference = "Stop"

$ClaudeDir = Join-Path (Resolve-Path -LiteralPath $ProjectDir).Path ".claude"
$SettingsPath = Join-Path $ClaudeDir "settings.local.json"
$Utf8NoBom = New-Object Text.UTF8Encoding $false

$Settings = [pscustomobject]@{}
if (Test-Path -LiteralPath $SettingsPath) {
    $Settings = Get-Content -LiteralPath $SettingsPath -Raw | ConvertFrom-Json
}
$Settings | Add-Member -NotePropertyName autoCompactWindow -NotePropertyValue $AutoCompactWindow -Force

New-Item -ItemType Directory -Force -Path $ClaudeDir | Out-Null
[IO.File]::WriteAllText($SettingsPath, ($Settings | ConvertTo-Json -Depth 20), $Utf8NoBom)
Write-Host "autoCompactWindow=$AutoCompactWindow written to $SettingsPath"
