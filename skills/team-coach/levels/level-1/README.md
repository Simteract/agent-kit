# Level 1: The vault and "Done when"

**Goal:** the user knows what the vault is, and can write a "Done when" that an agent can check in the running game.
**Time:** about 30 minutes.
**Needs:** `/team-setup` is finished. This session started after the setup, so it has the `unreal-mcp` tools.
**Stories:** `sure-but-wrong.md` (chunk 4).

## The planted mistake
The practice task `tasks/coach-jump-higher.md` has a "Done when" that nobody can check: "The jump feels better." An agent will report "done", and nobody can say if that is true.

Plant it in chunk 2: copy `coach-jump-higher.md` from this folder into `<vault>/tasks/`.

Hints, one per message:
1. "Read the Done when line again. Imagine that the agent says: done. How would you check it?"
2. "Feels better for whom? Could two people disagree?"
3. "A good check gives the same answer, no matter who checks it. Does this line do that?"

## Chunks

### 1. The vault
- **Say:** The vault is a folder of notes that every agent reads. Agents forget everything between sessions, like a new colleague every morning. The vault is their notebook. `MEMORY.md` is the first page: the rules.
- **Try:** Open the vault folder in Explorer or Obsidian. Open `MEMORY.md`.
- **Ask:** Find one rule in `MEMORY.md`. Why do you think it is there?
- **Listen for:** any rule, plus a reason. Any honest reason is fine. Connect it to "agents forget".

### 2. A task file
- **Coach does:** plant `coach-jump-higher.md`.
- **Say:** Each piece of work is one task file in `tasks/`. It says what to do, why, and how to know it is done. I put a practice task there for you.
- **Try:** Open `tasks/coach-jump-higher.md` and read it.
- **Ask:** In your own words: what should the agent change?
- **Listen for:** "make the character jump higher".

### 3. Find the mistake
- **Say:** The "Done when" list is the most important part. It is the agent's finish line. This task has a mistake in it.
- **Try:** Read the "Done when" line again.
- **Ask:** What is wrong with it?
- **Listen for:** it cannot be checked, it is a feeling, two people can disagree. Use the hints when the answer is off.

### 4. Why it matters
- **Say:** Agents often sound sure, even when they are wrong. With "the jump feels better", the agent changes a number, says "done", and you cannot prove it either way. A good check is something that you can see or measure in the running game.
- **Ask:** Offer the story `sure-but-wrong.md`. Then ask: what could you measure about a jump?
- **Listen for:** the height, the time in the air, a screenshot at the top of the jump.

### 5. Write a better "Done when"
- **Say:** A good "Done when" line is one check in the running game, with a number or a clear yes or no. Example: "The character reaches at least 1.5 times the old jump height."
- **Try:** Edit the "Done when" in the task file. Write 2 or 3 lines. Tip: also keep what must not break, for example "the character still lands on the floor".
- **Ask:** Read your lines to me. Could an agent check each one alone?
- **Listen for:** measurable lines, one check per line, in the running game. Help the user fix a vague line, but let the user write it.

### 6. Let an agent do it
- **Say:** Now an agent does the task. It reads the task file, changes the game, and checks your lines in the running game with the editor tools.
- **Try:** Type: "Do the task `tasks/coach-jump-higher.md`. Check every Done when line in the running game and report." You can also let this session do it: then say "go".
- **Ask:** When the report comes: which of your lines did the agent check, and how?
- **Listen for:** the user compares the report with the lines, one by one. Praise it when the user notices a line without proof.

### 7. Check it yourself
- **Say:** The last check is yours. A report is a claim. The game is the truth.
- **Try:** Open the project in the Unreal Editor and press Play. Jump. Or open the screenshot that the agent saved.
- **Ask:** Does the game match the report?
- **Listen for:** a yes or no from the user's own look.

### 8. Wrap up
- **Say:** Three rules from this level: the vault is the agents' memory. Every task has a "Done when" that anyone can check. You trust the game, not the report.
- **Coach does:** set the task to `done` and delete the file, or keep it if the user wants. Update `coach.md`.
- **Ask:** Which of the three rules was new for you? Next is level 2: a lead gives work to a helper agent.
