# Level 4: A real team

**Goal:** the user can run a lead with two members in separate sessions, and knows which work can run at the same time and which cannot.
**Time:** about 60 minutes.
**Needs:** level 3 done. The Claude desktop app. Visual Studio for the C++ build.
**Stories:** `one-build-at-a-time.md` (chunk 3), `kill-by-name.md` (chunk 6), `dialog-freeze.md` (chunk 6).

## The planted mistake
The practice plan `coach-team-plan.md` starts two coders at the same time. Both tasks change C++ code in the same project, both need a build, and both need the one Unreal Editor to check their work. They will block and break each other.

Hints, one per message:
1. "Think about what each coder needs on this computer to do its task."
2. "How many Unreal Editors can run for this project at once? How many builds?"
3. "Read the rules in `MEMORY.md` again. Is there one about code?"

## Chunks

### 1. A real team
- **Say:** In a real team, each member is its own session in the sidebar, with its own role. The lead talks to you and to the members. Members talk to the lead, not to each other. The task files and the vault hold the state, not the chats.
- **Ask:** Why should the state live in files, not in the chats?
- **Listen for:** a chat can end, get compacted (shortened) or be replaced by a fresh one. Files stay.

### 2. The plan
- **Coach does:** copy `coach-team-plan.md` into the vault root, and the two task files `coach-double-jump.md` and `coach-pad-sound.md` into `<vault>/tasks/`.
- **Try:** Open `coach-team-plan.md` and read it.
- **Ask:** Is this a good plan? Is something risky?
- **Listen for:** the two coders run at once. Use the hints.

### 3. Why it breaks
- **Say:** Both coders change C++ code. A build needs the editor closed. One coder closes the editor while the other one tests in it. Or two builds run at once and fail in strange ways. Rule: only one member writes code at a time.
- **Ask:** Offer the story `one-build-at-a-time.md`. Then ask: what work could run at the same time as a coder?
- **Listen for:** work that does not build or need the editor, for example writing the next task, a design question, or art outside the engine.

### 4. Fix the plan
- **Try:** Edit `coach-team-plan.md`. Make the coders run one after the other. Add a tester: a member that checks the finished task in the game and reports to the lead.
- **Ask:** Read me the new order.
- **Listen for:** coder A, then tester for A, then coder B (it can start while A is tested only if the tester does not need a build), then tester for B. Accept any safe order.

### 5. Run the team
- **Say:** Now you are the lead's boss. You tell the lead "go". The lead starts the members, one at a time. Each member reports to the lead with a short message.
- **Coach does:** act as the lead with `/team-lead`. Start each member with `start_session` in the project folder, no worktree, auto mode. Follow the fixed plan.
- **Try:** Watch the sidebar. Open a member and read its report when it arrives.
- **Ask:** Which member is working now, and which one waits?

### 6. When something goes wrong
- **Say:** Things go wrong in real teams: a dialog in the editor blocks the tools, a member stops, a build fails. The lead sees it in the report or the task status, and decides. Members do not fix other members' work.
- **Ask:** Offer the stories `dialog-freeze.md` and `kill-by-name.md`. Then ask: a member reports "blocked: a save dialog is open in the editor". What do you do?
- **Listen for:** the user clicks the dialog away, then tells the lead to continue. Agents cannot click such dialogs.

### 7. Review and stop
- **Say:** At the end, the lead reviews each task like in level 2, tells you what is done and what is risky, and stops the members that have no work. An idle session costs nothing, but a forgotten one confuses the next start.
- **Try:** Play the game: the double jump and the jump pad sound.
- **Ask:** Does the game match the lead's summary?

### 8. Wrap up
- **Say:** You can now run a real team. The rules: one code writer at a time, the state lives in files, the lead reviews in the game, and you decide the priorities.
- **Coach does:** finish the tasks. Archive the member sessions after the user agrees. Update `coach.md` and congratulate the user in one line.
- **Ask:** What is the next feature you want your team to build? From now on, start work with `/team-lead`.
