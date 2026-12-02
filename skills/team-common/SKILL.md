---
name: team-common
description: Shared files of the agent team kit (Unreal editor bridge and editor scripts) used by the other team-* skills. Do not use it on its own.
---

# Team common

The other `team-*` skills use these files:
- `unreal/unreal-mcp-bridge.ps1`: connects Claude Code to the Unreal Editor MCP server.
- `unreal/launch-editor.ps1`, `close-editor.ps1`, `watch-editor.ps1`, `build-editor.ps1`: start, close, watch and build the editor.
- `install-manifest.json`: written by the installer. It lists the installed files and their checksums.
