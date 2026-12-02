# unreal-mcp-bridge.ps1 -- Stdio MCP server that forwards tool calls to the Unreal Editor MCP server.
#
# Not run by hand. The MCP client starts it. Register it once, see Scripts/README.md.
#
# The editor server runs in tool-search mode with 3 static tools, so the bridge declares them itself
# and connects to the editor on each call. Claude Code can start before the editor, and an editor
# restart needs no reconnect.
# Every image in a tool result is written to a PNG/JPEG file and replaced by its path: base64 text
# costs many tokens and the model cannot see it. call_tool takes an optional image_dir, else
# UNREAL_MCP_IMAGE_DIR, else %TEMP%\unreal-mcp-captures. UNREAL_MCP_URL overrides the editor URL.
# Invariants: stdout carries only JSON-RPC lines (diagnostics go to stderr), and requests are
# handled one at a time, so a long tool call delays the next one.

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Web.Extensions
[System.Net.ServicePointManager]::Expect100Continue = $false

$EditorUrl = if ($env:UNREAL_MCP_URL) { $env:UNREAL_MCP_URL } else { "http://127.0.0.1:8000/mcp" }
$DefaultImageDir = if ($env:UNREAL_MCP_IMAGE_DIR) { $env:UNREAL_MCP_IMAGE_DIR } else { Join-Path ([IO.Path]::GetTempPath()) "unreal-mcp-captures" }
$ImageExtensions = @{ "image/png" = "png"; "image/jpeg" = "jpg"; "image/jpg" = "jpg"; "image/bmp" = "bmp"; "image/webp" = "webp" }
$DefaultProtocolVersion = "2025-06-18"
# Automation test runs and Live Coding compiles can take long.
$RequestTimeoutMs = 3600000

$Json = New-Object System.Web.Script.Serialization.JavaScriptSerializer
$Json.MaxJsonLength = [int]::MaxValue
$Json.RecursionLimit = 1000

$Utf8 = New-Object System.Text.UTF8Encoding $false
$StdIn = New-Object System.IO.StreamReader ([Console]::OpenStandardInput(), $Utf8)
$StdOut = New-Object System.IO.StreamWriter ([Console]::OpenStandardOutput(), $Utf8)
$StdOut.AutoFlush = $true
$StdOut.NewLine = "`n"

$script:ProtocolVersion = $DefaultProtocolVersion
$script:SessionId = $null
$script:NextBridgeId = 1

$Tools = $Json.DeserializeObject(@'
[
  {
    "name": "list_toolsets",
    "description": "List all available toolsets with names and descriptions.",
    "inputSchema": { "type": "object", "properties": {} }
  },
  {
    "name": "describe_toolset",
    "description": "Get detailed information about a toolset including all tool names, descriptions, and input schemas.",
    "inputSchema": {
      "type": "object",
      "properties": {
        "toolset_name": { "type": "string", "description": "Name of the toolset to describe. Use list_toolsets to see available names." }
      },
      "required": ["toolset_name"]
    }
  },
  {
    "name": "call_tool",
    "description": "Call a tool by name. Provide toolset_name to call a toolset tool, or omit it to call a top-level MCP tool. Use list_toolsets and describe_toolset to discover available tools and their input schemas.",
    "inputSchema": {
      "type": "object",
      "properties": {
        "toolset_name": { "type": "string", "description": "Optional. Name of the toolset containing the tool. Omit to call a top-level MCP tool. Use list_toolsets to discover toolset names." },
        "tool_name": { "type": "string", "description": "Name of the tool to call, without toolset prefix. Use describe_toolset to discover tool names and input schemas." },
        "arguments": { "type": "object", "description": "Arguments to pass to the tool. Must match the tool's input schema. Defaults to an empty object." },
        "image_dir": { "type": "string", "description": "Optional. Absolute folder for images in the result, e.g. your scratchpad. The bridge saves each image there as a file and returns the path instead of base64. Open the file with Read to see it." }
      },
      "required": ["tool_name"]
    }
  }
]
'@)

function Write-Log([string]$Text) {
    [Console]::Error.WriteLine("unreal-mcp-bridge: $Text")
}

function Send-Message($Message) {
    $StdOut.WriteLine($Json.Serialize($Message))
}

# Returns the value or $null. The comma keeps an array value from being unrolled.
function Get-Value($Dict, [string]$Key) {
    if ($Dict -is [System.Collections.IDictionary] -and $Dict.ContainsKey($Key)) {
        return , $Dict[$Key]
    }
    return $null
}

function ConvertFrom-EditorBody([string]$Text, [string]$ContentType) {
    $Bodies = @()
    if ($ContentType -notmatch "text/event-stream") {
        if ($Text.Trim()) { $Bodies += $Text }
    }
    else {
        foreach ($Event in ($Text -split "\r?\n\r?\n")) {
            $Data = (($Event -split "\r?\n") | Where-Object { $_.StartsWith("data:") } | ForEach-Object { $_.Substring(5).TrimStart() }) -join "`n"
            if ($Data) { $Bodies += $Data }
        }
    }
    $Parsed = New-Object System.Collections.ArrayList
    foreach ($Body in $Bodies) {
        try { $Value = $Json.DeserializeObject($Body) } catch { continue }
        if ($Value -is [System.Array]) { foreach ($Item in $Value) { [void]$Parsed.Add($Item) } }
        elseif ($null -ne $Value) { [void]$Parsed.Add($Value) }
    }
    return , $Parsed.ToArray()
}

# Sends 1 JSON-RPC message to the editor. Returns the HTTP status, the session header and the parsed messages.
function Invoke-Editor($Message, [string]$SessionId) {
    $Body = $Utf8.GetBytes($Json.Serialize($Message))
    $Request = [System.Net.HttpWebRequest]::Create($EditorUrl)
    $Request.Method = "POST"
    $Request.Proxy = $null
    $Request.ContentType = "application/json"
    $Request.Accept = "application/json, text/event-stream"
    $Request.Headers["MCP-Protocol-Version"] = $script:ProtocolVersion
    if ($SessionId) { $Request.Headers["Mcp-Session-Id"] = $SessionId }
    $Request.Timeout = $RequestTimeoutMs
    $Request.ReadWriteTimeout = $RequestTimeoutMs
    $Request.ContentLength = $Body.Length
    $RequestStream = $Request.GetRequestStream()
    try { $RequestStream.Write($Body, 0, $Body.Length) } finally { $RequestStream.Dispose() }

    try {
        $Response = $Request.GetResponse()
    }
    catch [System.Net.WebException] {
        $Response = $_.Exception.Response
        if (-not $Response) { throw }
    }
    try {
        $Reader = New-Object System.IO.StreamReader ($Response.GetResponseStream(), $Utf8)
        $Text = $Reader.ReadToEnd()
        return @{
            Status    = [int]$Response.StatusCode
            SessionId = $Response.Headers["Mcp-Session-Id"]
            Messages  = (ConvertFrom-EditorBody $Text ([string]$Response.ContentType))
        }
    }
    finally {
        $Response.Dispose()
    }
}

# Opens 1 editor session and reuses it until the editor forgets it (HTTP 404) or a call fails.
function Get-EditorSession {
    if ($script:SessionId) { return $script:SessionId }
    $Init = Invoke-Editor @{
        jsonrpc = "2.0"
        id      = "bridge-$($script:NextBridgeId)"
        method  = "initialize"
        params  = @{ protocolVersion = $script:ProtocolVersion; capabilities = @{}; clientInfo = @{ name = "unreal-mcp-bridge"; version = "1.0.0" } }
    } $null
    $script:NextBridgeId++
    if ($Init.Status -ne 200 -or -not $Init.SessionId) {
        throw "The editor refused initialize with HTTP $($Init.Status)."
    }
    [void](Invoke-Editor @{ jsonrpc = "2.0"; method = "notifications/initialized" } $Init.SessionId)
    $script:SessionId = $Init.SessionId
    return $script:SessionId
}

function Invoke-Forward($Message) {
    $IdJson = $Json.Serialize((Get-Value $Message "id"))
    for ($Attempt = 0; $Attempt -lt 2; $Attempt++) {
        $Response = Invoke-Editor $Message (Get-EditorSession)
        if ($Response.Status -eq 404 -and $Attempt -eq 0) {
            $script:SessionId = $null
            continue
        }
        foreach ($Candidate in $Response.Messages) {
            if ($Candidate -is [System.Collections.IDictionary] -and $Candidate.ContainsKey("id") -and $Json.Serialize($Candidate["id"]) -eq $IdJson) {
                return $Candidate
            }
        }
        throw "The editor sent HTTP $($Response.Status) without a reply."
    }
}

# Writes 1 base64 image to the context folder and returns the absolute path.
function Save-Image([string]$Base64, [string]$MimeType, $Context) {
    $Extension = $ImageExtensions[$MimeType.ToLowerInvariant()]
    if (-not $Extension) { $Extension = "bin" }
    [void][IO.Directory]::CreateDirectory($Context.ImageDir)
    $Stamp = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH-mm-ss-fffZ")
    $Path = [IO.Path]::GetFullPath((Join-Path $Context.ImageDir ("{0}_{1}_{2}.{3}" -f $Stamp, $Context.ToolName, $Context.Count, $Extension)))
    $Context.Count++
    [IO.File]::WriteAllBytes($Path, [Convert]::FromBase64String($Base64))
    return $Path
}

# Replaces every nested {mimeType, data} image object with {mimeType, saved_to}. Returns $true when it saved one.
function Save-NestedImages($Value, $Context) {
    $Saved = $false
    if ($Value -is [System.Collections.IDictionary]) {
        $MimeType = $null
        foreach ($Key in @("mimeType", "MimeType", "mime_type")) {
            if ($Value.ContainsKey($Key)) { $MimeType = $Value[$Key]; break }
        }
        $DataKey = $null
        foreach ($Key in @("data", "Data")) {
            if ($Value.ContainsKey($Key)) { $DataKey = $Key; break }
        }
        if ($MimeType -is [string] -and $MimeType.StartsWith("image/") -and $DataKey -and $Value[$DataKey] -is [string] -and $Value[$DataKey].Length -gt 0) {
            $Value["saved_to"] = Save-Image $Value[$DataKey] $MimeType $Context
            [void]$Value.Remove($DataKey)
            $Saved = $true
        }
        foreach ($Key in @($Value.Keys)) {
            if (Save-NestedImages $Value[$Key] $Context) { $Saved = $true }
        }
    }
    elseif ($Value -is [System.Array]) {
        foreach ($Item in $Value) {
            if (Save-NestedImages $Item $Context) { $Saved = $true }
        }
    }
    return $Saved
}

# Moves image content blocks and base64 images inside JSON text into files. A failure leaves the result as it was.
function Save-ResultImages($Result, $Context) {
    $Content = Get-Value $Result "content"
    if (-not ($Content -is [System.Array])) { return }
    try {
        $NewContent = New-Object System.Collections.ArrayList
        foreach ($Item in $Content) {
            $Type = Get-Value $Item "type"
            if ($Type -eq "image" -and (Get-Value $Item "data") -is [string]) {
                $Path = Save-Image $Item["data"] ([string](Get-Value $Item "mimeType")) $Context
                [void]$NewContent.Add(@{ type = "text"; text = "Image saved to $Path. Open it with Read to see it." })
                continue
            }
            $Text = Get-Value $Item "text"
            if ($Type -eq "text" -and $Text -is [string] -and $Text.Contains("image/")) {
                $Parsed = $null
                try { $Parsed = $Json.DeserializeObject($Text) } catch { }
                if ($null -ne $Parsed -and (Save-NestedImages $Parsed $Context)) {
                    $Item["text"] = $Json.Serialize($Parsed)
                }
            }
            [void]$NewContent.Add($Item)
        }
        $Result["content"] = $NewContent.ToArray()
        $Structured = Get-Value $Result "structuredContent"
        if ($null -ne $Structured) { [void](Save-NestedImages $Structured $Context) }
    }
    catch {
        $Result["content"] = @($Content) + @(@{ type = "text"; text = "The bridge could not save an image ($($_.Exception.Message))." })
    }
}

function New-EditorDownResult([string]$Reason) {
    return @{
        content = @(@{
            type = "text"
            text = "Unreal Editor MCP server is not reachable at $EditorUrl ($Reason). Start the editor, or wait until it has finished loading, then call the tool again."
        })
        isError = $true
    }
}

function Invoke-Handle($Message) {
    $Id = Get-Value $Message "id"
    $Method = Get-Value $Message "method"
    switch ($Method) {
        "initialize" {
            $Requested = Get-Value (Get-Value $Message "params") "protocolVersion"
            $script:ProtocolVersion = if ($Requested) { [string]$Requested } else { $DefaultProtocolVersion }
            Send-Message @{
                jsonrpc = "2.0"
                id      = $Id
                result  = @{
                    protocolVersion = $script:ProtocolVersion
                    capabilities    = @{ tools = @{ listChanged = $false } }
                    serverInfo      = @{ name = "unreal-mcp-bridge"; version = "1.0.0" }
                    instructions    = "Tools of the running Unreal Editor. Use list_toolsets, then describe_toolset, then call_tool. Calls fail with a clear message while the editor is closed."
                }
            }
            return
        }
        "ping" {
            Send-Message @{ jsonrpc = "2.0"; id = $Id; result = @{} }
            return
        }
        "tools/list" {
            Send-Message @{ jsonrpc = "2.0"; id = $Id; result = @{ tools = $Tools } }
            return
        }
        "tools/call" {
            $Params = Get-Value $Message "params"
            $CallArguments = Get-Value $Params "arguments"
            $ImageDir = Get-Value $CallArguments "image_dir"
            if (-not $ImageDir) { $ImageDir = $DefaultImageDir }
            $ToolName = Get-Value $CallArguments "tool_name"
            if (-not $ToolName) { $ToolName = Get-Value $Params "name" }
            if (-not $ToolName) { $ToolName = "tool" }
            if ($CallArguments -is [System.Collections.IDictionary]) { [void]$CallArguments.Remove("image_dir") }
            $Context = @{ ImageDir = [string]$ImageDir; ToolName = ([string]$ToolName -replace "[^A-Za-z0-9_-]", "_"); Count = 0 }
            try {
                $Reply = Invoke-Forward $Message
                $Result = Get-Value $Reply "result"
                if ($null -ne $Result) { Save-ResultImages $Result $Context }
                $Reply["id"] = $Id
                Send-Message $Reply
            }
            catch {
                $script:SessionId = $null
                Send-Message @{ jsonrpc = "2.0"; id = $Id; result = (New-EditorDownResult $_.Exception.Message) }
            }
            return
        }
        "notifications/cancelled" {
            if ($script:SessionId) {
                try { [void](Invoke-Editor $Message $script:SessionId) } catch { }
            }
            return
        }
        default {
            if ($null -ne $Id) {
                Send-Message @{ jsonrpc = "2.0"; id = $Id; error = @{ code = -32601; message = "Method not found: $Method" } }
            }
        }
    }
}

while ($true) {
    $Line = $StdIn.ReadLine()
    if ($null -eq $Line) { break }
    if (-not $Line.Trim()) { continue }
    $Message = $null
    try { $Message = $Json.DeserializeObject($Line) }
    catch {
        Send-Message @{ jsonrpc = "2.0"; id = $null; error = @{ code = -32700; message = "Parse error" } }
        continue
    }
    if (-not ($Message -is [System.Collections.IDictionary])) { continue }
    try {
        $null = Invoke-Handle $Message
    }
    catch {
        Write-Log $_.Exception.Message
        $FailedId = Get-Value $Message "id"
        if ($null -ne $FailedId) {
            Send-Message @{ jsonrpc = "2.0"; id = $FailedId; error = @{ code = -32603; message = "Bridge error: $($_.Exception.Message)" } }
        }
    }
}
