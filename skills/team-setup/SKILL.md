---
name: team-setup
description: Sets up an agent team for a project - interviews the user, creates the shared vault, sets up an Unreal Engine 5 project with agent editor tools, and defines the team roles. Use it when the user asks to set up, start or create an agent team, or runs /team-setup.
---

# Team setup

## Steps
1. Interview the user. Ask one question at a time, in plain words.
   - What is the project? New Unreal project from a template, or an existing one?
   - Where should the vault go? It must be outside the project folder.
   - Which learning level? Level 1 for a first try.
   - Which roles does the project need? Suggest a small team.
   - Which Claude plan do you use (Pro, Max, Team, Enterprise)? This sets the model and effort of each role. See "Model and effort" below.
   - Where should the agent work rules go? See "Agent work rules" below.
   - Add the optional writing style rules? Add the optional code comment rules?
2. Create the vault from `vault-template/`, outside the project folder.
3. Link the vault to the Claude memory folder of the project with a directory junction (`mklink /J`), never a symlink:
   - Link: `%USERPROFILE%\.claude\projects\<key>\memory`. The key is the full project folder path with each character that is not a letter, a digit or `-` changed to `-`. Example: `C:\Games\My Game` gives `C--Games-My-Game`.
   - Target: the vault folder.
   - If the memory folder already has files, show them to the user and ask before you move them into the vault.
   - Result: Claude loads the vault `MEMORY.md` in every session that starts in the project folder, and auto memory writes go into the vault. A session in another folder (for example a git worktree) does not get the vault.
4. Prepare the Unreal project. Enable the plugins before the build, so that one build is enough:
   - New project: run `unreal/New-UEProjectFromTemplate.ps1`. The destination can be the current folder when it is empty.
   - Run `unreal/Enable-AgentKit.ps1 -Project <path to .uproject>`.
   - Run `../team-common/unreal/build-editor.ps1 -Project <path to .uproject>`.
5. Register the editor bridge for the project folder, from cmd or bash (not Windows PowerShell 5.1):
   `claude mcp add --scope local unreal-mcp -- powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File <skills>\team-common\unreal\unreal-mcp-bridge.ps1`
6. Write the role prompts into the vault (`roles/<role>.md`), based on the interview. Fill the Model and Effort columns in `team.md` (see "Model and effort"). Tell the user each choice and its reason in one line.
7. Write the agent work rules (see below).
   Then run `Set-TeamSettings.ps1 -ProjectDir <project folder>`. It sets auto compact at 400000 tokens for all team sessions. Use `-AutoCompactWindow` only when the user asks for another value.
8. Smoke check: launch the editor, call one tool through the bridge, close the editor. This session started before step 5, so it does not have the `unreal-mcp` tools. Run the bridge script directly for the check.
9. Hand over. The lead needs a new session in the project folder: only a new session loads the vault, the work rules and the editor tools. Offer two ways:
   - The user starts it: a new session in the project folder, then `/team-coach` (learning levels) or `/team-lead`.
   - You start it: `start_session` in the project folder, no worktree, auto mode, with the prompt `/team-coach` or `/team-lead`. Then call `detach_session` on it at once. A detached lead is a top-level session. Without the detach, every lead turn wakes this setup session and costs tokens for nothing.
   After the hand-over, this setup session is done. Tell the user that they can archive it.

## Model and effort
Each role gets the model and the effort that fit its work. Effort is how long the model thinks before it answers. More effort is slower and uses more of the plan's usage.

Start from this table:

| Kind of work | Example roles | Model | Effort |
|---|---|---|---|
| Plan, decide, review, talk to the user | lead, architect | Opus | high |
| Write and build code | coder | Sonnet | high |
| Hard systems code: physics, networking, engine changes | coder for such a project | Opus | high |
| Run the game and check "Done when" lines | tester | Sonnet | medium |
| Simple edits: notes, renames, data files | helper | Haiku | low |

Change it with the interview:
- Pro plan: the limits run out fast. Move each role one step cheaper, but keep the lead on Opus.
- Max, Team or Enterprise plan: use the table as it is.
- The user names a hard or a simple project: move the coder up or down one step.
- The user names a model or an effort: use it.

Write the model family (Opus, Sonnet, Haiku) and the effort (low, medium, high, xhigh, max) into `team.md`. The lead picks the newest model of that family from the app's model list when it starts a member.

## Agent work rules
Claude loads a `CLAUDE.md` file into every session by itself, members and subagents too. The rules there make reports short and honest.

Ask the user where the rules go. Explain each choice in one sentence:
1. `<project>\CLAUDE.md` (default): version control shares the rules with the whole team.
2. `<project>\CLAUDE.local.md`: only this user. Add it to the version control ignore list.
3. `%USERPROFILE%\.claude\CLAUDE.md`: all projects of this user.

Build the section from `claude-md/core.md`. Put each optional file the user chose (`claude-md/writing-style.md`, `claude-md/code-comments.md`) before the `<!-- agent-kit:end -->` line.

- The file does not exist: create it with the section.
- The file has a section between `<!-- agent-kit:begin -->` and `<!-- agent-kit:end -->`: show the user the difference and replace the section only after a yes.
- The file has no section: append the section. Never change the text outside the markers.
- A rule in the file contradicts a kit rule: show both to the user and let the user choose.
