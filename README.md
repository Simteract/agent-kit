# Agent team kit

Status: first version (0.1.0). It was tested from the install to the last learning level on one computer. Tell the kit owner what goes wrong for you.

This kit lets you work on an Unreal Engine 5 game with a small team of AI agents in the Claude desktop app. One agent is the **lead**. You tell the lead what you want. The lead splits the work into small tasks and gives each task to another agent (a **member**). You can watch and talk to every agent.

The kit also teaches you how to work this way, step by step, in 4 levels. You do not need to know how to code.

## Words you will see

- **Agent**: a Claude session that works on its own. It can read and change files and run tools.
- **Session**: one conversation with Claude. Each agent is one session. In the Claude desktop app, your sessions are listed on the left (the sidebar).
- **Skill**: a set of instructions that teaches Claude a job, for example "set up a team". You start a skill by typing `/` and its name, for example `/team-setup`.
- **Vault**: a folder of notes that all agents share: the rules, the plan and the tasks. You can read it with any text editor or with Obsidian. It is not inside your game project.
- **Task file**: one note in the vault for one piece of work. Every task has a **"Done when"** list: checks that must be true in the running game, for example "the character jumps when I press Space".
- **MCP**: the way Claude talks to the Unreal Editor. With it, an agent can start the game, press keys, and take screenshots.

## What you need

- Windows 10 or 11.
- The **Claude desktop app** with a paid Claude plan (Pro, Max, Team or Enterprise). Sign in, then open the **Code** tab.
- **Unreal Engine 5.8**, installed from the Epic Games Launcher.
- **Visual Studio 2022** with the "Game development with C++" workload. Unreal needs it to build C++ projects. The Epic Games Launcher can install it for you.

## Install

1. On the company GitHub page of this kit, click the green **Code** button, then **Download ZIP**.
2. Before you unzip: right-click the zip file, choose **Properties**, tick **Unblock** if you see it, and click **OK**. Windows then lets the scripts run.
3. Unzip the file anywhere, for example into your Downloads folder.
4. Open the unzipped folder and double-click **`install.cmd`**. A black window opens and shows "Agent team kit ... installed". Press any key to close it.

The installer copies the skills into `%USERPROFILE%\.claude\skills`. You can delete the zip and the unzipped folder after that.

## First steps

1. Open the Claude desktop app and go to the **Code** tab.
2. Start a new session. As the folder, pick the folder of your game project. For a new game, pick an empty folder where the game should go.
3. Type **`/team-setup`** and press Enter.
4. Answer Claude's questions. It asks one thing at a time, for example:
   - Do you want a new game from an Unreal template, or do you have a project?
   - Where should the vault go?
   - Is this your first time? (Then you start with level 1.)
   - Where should the agent work rules go? (See "Agent work rules" below.)
5. Claude sets everything up and checks that the Unreal Editor tools work. The editor opens and closes again during this check.
6. Start a new session in the same folder. This session is your lead. Only a new session has the Unreal Editor tools and the vault rules. Type `/team-coach` to learn step by step, or `/team-lead` to start work.
## How a normal day looks

1. You open the lead's session and say what you want, in plain words. For example: "The player should be able to pick up coins."
2. The lead writes task files and asks you to agree on them.
3. The lead starts member sessions. They show up in the sidebar under the lead. You can click one to see what it does.
4. Each member does its task and checks the "Done when" list in the running game.
5. The lead reviews the work, shows you screenshots, and tells you what is done and what is risky.
6. You play the game and give feedback. The lead turns your feedback into new tasks.

## The 4 learning levels

Start the coach with **`/team-coach`**. Each level is one small exercise with one mistake hidden in it. You find the mistake with the coach's help.

1. **The vault and "Done when"**: one agent, one task, clear checks.
2. **A lead and a helper**: the lead gives a task to a helper agent and reviews the result.
3. **Plan first, then build**: one agent plans the change, a fresh agent builds it.
4. **A real team**: several agents in separate sessions work together.

The coach teaches in small steps. Each step is a short idea, one thing for you to do, and one question. You answer in your own words. Say "more" if a step is not clear, "skip" to go on, or "stop" to pause. The coach saves your progress in the vault, so you can continue later. Levels 3 and 4 build C++ code, so they need Visual Studio.

The coach also tells short real stories of what went wrong in agent teams, and it can check your vault: type `/team-coach` and ask for a health check.

## Agent work rules

`/team-setup` writes a few rules for the agents into a file named `CLAUDE.md`. Claude reads this file at the start of every session by itself. The rules tell the agents to:

- report the result in a few words, not a long story,
- always say what failed, what they skipped and what is risky,
- stay quiet while they work, unless they have a question for you.

By default the file goes into your project folder, so your whole team gets the same rules. You can also keep the rules only for yourself. The rules are between the lines `<!-- agent-kit:begin -->` and `<!-- agent-kit:end -->`. You can change them with any text editor.

`/team-setup` also sets **auto compact** at 400,000 tokens for every session in your project folder. A token is a small piece of text, about 3/4 of a word. When a conversation gets that long, Claude writes a summary of it and continues from the summary. The setting is in `<project>\.claude\settings.local.json`. It stays on your computer.

## Good habits

- Write a clear "Done when" for every task. "It works" is not a check.
- Give the agent one task at a time.
- Read what the agent reports. It also tells you what it did not test.
- Save your work in the Unreal Editor before an agent closes it.
- The agents do not use version control (Git or Plastic). You decide what to keep.

## What the agents can do on your computer

- They can read and change files in your project folder and in the vault.
- With MCP they can control the open Unreal Editor: start and stop the game, press keys, take screenshots, and run console commands, including Python.
- They ask you before an action when the session's permission mode says so. You can change the mode at the bottom of each session.
- The Unreal Editor MCP server listens only on your own computer (localhost).

## Remove the kit

Double-click **`uninstall.cmd`** in the unzipped folder. It removes the skills that the installer copied. It keeps a file that you changed. Your projects and your vault stay as they are.

## Problems

- **"Windows protected your PC"** when you double-click `install.cmd`: click **More info**, then **Run anyway**. Or unblock the zip file first (Install, step 2).
- **The Code tab does not show the skills**: start a new session after the install.
- **Agents cannot reach the Unreal Editor**: the editor must be open. Ask the agent to start it, or open the project yourself and wait until it has finished loading.
- **A dialog in the Unreal Editor waits for a click**: agents cannot click it. Click it yourself, then tell the agent to continue.

## What is inside

- `skills/team-setup`: sets up the vault, the Unreal project, the editor tools and the agent work rules (`claude-md/`).
- `skills/team-lead`, `skills/team-member`: how the lead and the members work.
- `skills/team-verify`: how agents check their work in the running game.
- `skills/team-coach`: the learning levels and real stories.
- `skills/team-common`: shared scripts, for example the bridge between Claude and the Unreal Editor.
- `skills/team-setup/unreal/Plugins/AgentKitToolset`: an Unreal Editor plugin that gives agents extra tools (play, press keys, screenshots). It is copied into your game project.

## License

MIT. See `LICENSE`.
