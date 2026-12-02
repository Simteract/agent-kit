# Level 3: Plan first, then build

**Goal:** the user knows why a plan comes before the build, and that the plan must be complete in the task file, because a fresh session sees nothing else.
**Time:** about 45 minutes. The coder builds C++ code, so the build takes some minutes.
**Needs:** level 2 done. The Claude desktop app, so the lead can start sessions that show in the sidebar. Visual Studio for the C++ build.
**Stories:** `tools-after-start.md` (chunk 5), `permission-prompts.md` (chunk 5).

## The planted mistake
The practice task `tasks/coach-jump-pad.md` has a "Design" section from an earlier architect session. The design points to things that are only in that old chat: "the launch strength we agreed on" and "the spot we discussed". A fresh coder session cannot see that chat. It will guess.

Hints, one per message:
1. "Pretend you are the coder. You know nothing, only this file. Can you build it?"
2. "Which words in the Design point to something that is not in the file?"
3. "Look for 'agreed' and 'discussed'. Where is that agreement written?"

## Chunks

### 1. Why plan first
- **Say:** For a bigger change, one agent plans and another one builds. The planner is the architect. A plan is cheap to change. Code is expensive to change. You review the plan before anyone builds.
- **Ask:** Why would a mistake in the plan be cheaper than a mistake in the code?
- **Listen for:** a plan is short and easy to change, and code takes time to write, build and test.

### 2. Fresh sessions
- **Say:** The coder starts in a fresh session: a new conversation with a clean memory. It reads the vault and the task file, nothing else. So the task file is the only bridge between the architect and the coder.
- **Ask:** What happens to things that the architect said only in its chat?
- **Listen for:** they are lost for the coder.

### 3. Read the design
- **Coach does:** copy `coach-jump-pad.md` from this folder into `<vault>/tasks/`.
- **Try:** Open `tasks/coach-jump-pad.md`. Read the Goal and the Design.
- **Ask:** There is a mistake in the Design. Can you find it?
- **Listen for:** "agreed" and "discussed" point to a chat that the coder cannot see. The strength and the place are unknown. Use the hints.

### 4. Fix the plan
- **Say:** You are the one who decides. Write the missing facts into the task file. Use numbers and names, so nobody has to guess.
- **Try:** Edit the Design. Write the launch strength (for example: the player rises about 3 times as high as a normal jump) and the place (for example: 5 meters in front of the player start).
- **Ask:** Read the Design again as the coder. Can you build it now without asking anyone?
- **Listen for:** a concrete strength and a concrete place. Check that the "Done when" fits the new values.

### 5. Start the coder
- **Say:** Now the lead starts a coder in a new session. You see it in the sidebar. It needs two things to work well: it starts in the project folder, so it has the vault and the editor tools, and it starts in the auto permission mode, so you do not have to approve every step.
- **Ask:** Offer the stories `tools-after-start.md` and `permission-prompts.md`.
- **Coach does:** start the coder session with `start_session`: the project folder, no worktree, auto mode. The prompt: "You are the coder. Use /team-member. Your task is `tasks/coach-jump-pad.md`."
- **Try:** Click the coder session in the sidebar and watch it for a moment. Do not type there.

### 6. Review
- **Say:** The coder reports to the lead. The review is the same as in level 2: each "Done when" line needs proof.
- **Try:** When the report comes, read it next to the task file. Then press Play in the editor and step on the jump pad yourself.
- **Ask:** Does the jump pad do what your Design says?
- **Listen for:** the user checks the strength and the place against the numbers they wrote.

### 7. Wrap up
- **Say:** Three rules: plan first, review the plan, then build. The task file must hold the whole plan, because a fresh session knows nothing else. Words like "as agreed" are a warning sign.
- **Coach does:** finish the task. Archive the coder session after the user agrees. Update `coach.md`.
- **Ask:** Where would you write a decision that you make in a chat with the lead? Next is level 4: a real team.
