# Verify an Unreal Engine 5 project

- Build: `team-common/unreal/build-editor.ps1`. Close the editor first.
- Blueprints: `UnrealEditor-Cmd.exe <project> -run=CompileAllBlueprints -unattended -nullrhi`.
- Editor tools over MCP (the `unreal-mcp` server): start the editor with `team-common/unreal/launch-editor.ps1`.
  - Play: `EditorToolset.EditorAppToolset.StartPIE`, then `AgentKitToolset.PlaySessionToolset.PausePIE`.
  - Act: `AgentKitToolset.PlayerToolset.PressKey` or `InjectAction`, then `PlaySessionToolset.AdvancePIE`.
  - Look: `AgentKitToolset.CaptureToolset.CaptureGameView` saves a PNG. Open it with Read.
  - Inspect: `PlayerToolset.GetPlayerInfo` (location and velocity), `GetSurroundings`.
  - Stop: `EditorAppToolset.StopPIE`. Close with `team-common/unreal/close-editor.ps1`.
- Automation tests: `AutomationTestToolset`. The kit has not tested this toolset yet.

## Measure, do not guess
- Measure a value before and after the change in the same way, for example the velocity or the height at a fixed time after a key press.
- Pause PIE, act, then advance a fixed time. The same steps give the same numbers.
- Pick a test spot with open ground. A small level can stop the character before the check ends. Say so in the report instead of using a weaker check.

## Traps
- Pass every parameter in a tool's schema, also optional ones.
- Do not call MCP tools while automation tests run.
- A save dialog or an error dialog freezes MCP calls. Ask the user to click it away.
- Close only an editor that you started yourself.
- Live Coding is not enough for a new class or a new property. Close the editor, run `build-editor.ps1`, and open the editor again. A level saved with a class from Live Coding can break after a restart.
- Live Coding does not run the constructor again. A Blueprint keeps the old default value until the editor restarts after a full build. Changing the value on the Blueprint default object in memory makes the asset dirty, and the editor then asks to save it.
- `TeleportPawn` can leave the character frozen. Restart PIE instead.
- A key hold with the duration -1 stops after the first `AdvancePIE`. Use a timed hold.
