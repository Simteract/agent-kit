param(
    [Parameter(Mandatory)] [string] $EngineRoot,
    [Parameter(Mandatory)] [string] $TemplateName,
    [Parameter(Mandatory)] [string] $ProjectName,
    [Parameter(Mandatory)] [string] $DestFolder,
    [string] $EngineAssociation = "5.8",
    [string] $DetailLevel = "High"
)
$ErrorActionPreference = "Stop"

$src = Join-Path $EngineRoot "Templates\$TemplateName"
$defsText = Get-Content (Join-Path $src "Config\TemplateDefs.ini") -Raw

function Expand-Tokens([string] $s) {
    $s.Replace("%TEMPLATENAME_UPPERCASE%", $TemplateName.ToUpper()).
      Replace("%TEMPLATENAME_LOWERCASE%", $TemplateName.ToLower()).
      Replace("%TEMPLATENAME%", $TemplateName).
      Replace("%PROJECTNAME_UPPERCASE%", $ProjectName.ToUpper()).
      Replace("%PROJECTNAME_LOWERCASE%", $ProjectName.ToLower()).
      Replace("%PROJECTNAME%", $ProjectName)
}

$foldersToIgnore = [regex]::Matches($defsText, '(?m)^FoldersToIgnore=(.+?)\s*$') | ForEach-Object { (Expand-Tokens $_.Groups[1].Value.Trim('"')).Replace('\','/') }
$filesToIgnore   = [regex]::Matches($defsText, '(?m)^FilesToIgnore=(.+?)\s*$')   | ForEach-Object { (Expand-Tokens $_.Groups[1].Value.Trim('"')).Replace('\','/') }
$folderRenames   = [regex]::Matches($defsText, '(?m)^FolderRenames=\(From="(.+?)",To="(.+?)"\)') | ForEach-Object { @{ From = Expand-Tokens $_.Groups[1].Value; To = Expand-Tokens $_.Groups[2].Value } }
$replacements = @(
    @{ From = $TemplateName.ToUpper(); To = $ProjectName.ToUpper(); Case = $true },
    @{ From = $TemplateName.ToLower(); To = $ProjectName.ToLower(); Case = $true },
    @{ From = $TemplateName;           To = $ProjectName;           Case = $false }
)
$textExt = @("cpp", "h", "ini", "cs")
$packMounts = [regex]::Matches($defsText, '(?m)^SharedContentPacks=\(MountName="(.+?)"') | ForEach-Object { $_.Groups[1].Value }

function Replace-All([string] $text) {
    $i = 0
    foreach ($r in $replacements) {
        $opt = if ($r.Case) { [System.Text.RegularExpressions.RegexOptions]::None } else { [System.Text.RegularExpressions.RegexOptions]::IgnoreCase }
        $text = [regex]::Replace($text, [regex]::Escape($r.From), "@@REPL$i@@", $opt)
        $i++
    }
    $i = 0
    foreach ($r in $replacements) { $text = $text.Replace("@@REPL$i@@", $r.To); $i++ }
    $text
}

# The user often starts the setup session in the empty game folder, so an empty folder is fine.
# Claude files (.claude, CLAUDE.md) in that folder are fine too. Any other file stops the script.
if (Test-Path -LiteralPath $DestFolder) {
    $existing = Get-ChildItem -LiteralPath $DestFolder -Force | Where-Object { $_.Name -notmatch '^(\.claude|CLAUDE(\.local)?\.md)$' }
    if ($existing) { throw "Destination is not empty: $DestFolder" }
}
New-Item -ItemType Directory -Force (Join-Path $DestFolder "Content") | Out-Null

$classRenames = @{}
Get-ChildItem $src -Recurse -File | ForEach-Object {
    $rel = $_.FullName.Substring($src.Length + 1).Replace('\', '/')
    if ($filesToIgnore -contains $rel) { return }
    foreach ($f in $foldersToIgnore) { if ($rel.StartsWith("$f/")) { return } }

    $dir = Split-Path $rel -Parent
    $dir = if ($dir) { $dir.Replace('\', '/') + "/" } else { "" }
    foreach ($fr in $folderRenames) { if ($rel.StartsWith($fr.From + "/")) { $dir = $fr.To + "/" + $dir.Substring($fr.From.Length + 1) } }

    $ext = $_.Extension.TrimStart('.')
    $base = [IO.Path]::GetFileNameWithoutExtension($_.Name)
    $newBase = if ($textExt -contains $ext) { Replace-All $base } else { $base }

    $dest = Join-Path $DestFolder ($dir + $newBase + "." + $ext)
    New-Item -ItemType Directory -Force (Split-Path $dest -Parent) | Out-Null
    Copy-Item $_.FullName $dest

    if ($textExt -contains $ext) {
        $content = [IO.File]::ReadAllText($dest)
        [IO.File]::WriteAllText($dest, (Replace-All $content), (New-Object Text.UTF8Encoding $false))
    }
    if ($ext -eq "h" -and $newBase -ne $base -and (Select-String -Path $dest -Pattern 'UCLASS\(' -Quiet)) {
        $classRenames[$base] = $newBase
    }
}

$engineIni = Join-Path $DestFolder "Config\DefaultEngine.ini"
$lines = @("", "[/Script/Engine.Engine]",
    "+ActiveGameNameRedirects=(OldGameName=`"/Script/$TemplateName`",NewGameName=`"/Script/$ProjectName`")",
    "+ActiveGameNameRedirects=(OldGameName=`"$TemplateName`",NewGameName=`"/Script/$ProjectName`")")
foreach ($k in $classRenames.Keys) { $lines += "+ActiveClassRedirects=(OldClassName=`"$k`",NewClassName=`"$($classRenames[$k])`")" }
$lines += @("", "[/Script/HardwareTargeting.HardwareTargetingSettings]", "TargetedHardwareClass=Desktop", "DefaultGraphicsPerformance=Maximum")
Add-Content -Path $engineIni -Value $lines -Encoding UTF8

$gameIni = Join-Path $DestFolder "Config\DefaultGame.ini"
$guid = [guid]::NewGuid().ToString("N").ToUpper()
(Get-Content $gameIni) -replace '^ProjectID=.*$', "ProjectID=$guid" | Set-Content $gameIni -Encoding UTF8

foreach ($mount in $packMounts) {
    $packContent = Join-Path $EngineRoot "Templates\TemplateResources\$DetailLevel\$mount\Content"
    if (-not (Test-Path $packContent)) { Write-Warning "Missing shared pack: $packContent"; continue }
    $packDest = Join-Path $DestFolder "Content\$mount"
    New-Item -ItemType Directory -Force $packDest | Out-Null
    Copy-Item "$packContent\*" $packDest -Recurse -Force
}

$uproject = Get-Content (Join-Path $src "$TemplateName.uproject") -Raw | ConvertFrom-Json
$uproject.EngineAssociation = $EngineAssociation
foreach ($m in $uproject.Modules) { $m.Name = $m.Name.Replace($TemplateName, $ProjectName) }
[IO.File]::WriteAllText((Join-Path $DestFolder "$ProjectName.uproject"), ($uproject | ConvertTo-Json -Depth 10), (New-Object Text.UTF8Encoding $false))

"Created $DestFolder"
"Class redirects: " + (($classRenames.GetEnumerator() | ForEach-Object { "$($_.Key)->$($_.Value)" }) -join ", ")
"Shared packs: " + ($packMounts -join ", ")
