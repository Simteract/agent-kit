# Level 2: A lead and a helper

**Goal:** the user can hand a task to a helper agent and review the result against the task file, not against the report.
**Time:** about 30 minutes.
**Needs:** level 1 done. This session has the `unreal-mcp` tools. The helper is a subagent: a second agent that this session starts. It gets the same tools.
**Stories:** `fresh-session.md` (chunk 1), `sure-but-wrong.md` (chunk 6).

## The planted mistake
The lead (you, the coach) writes a short brief for the helper instead of giving it the task file. The brief leaves out the third "Done when" line. The helper checks only what it knows, and then reports "all checks pass". The report is honest about the brief, but wrong about the task.

The user can catch it at two points: in chunk 4 (the brief) or in chunk 6 (the review). Both count.

Hints, one per message:
1. "Put the brief and the task file side by side. Is everything from the task in the brief?"
2. "Count the Done when lines in the task file. Now count them in the report."
3. "Which line has no proof in the report?"

## Chunks

### 1. Why a helper
- **Say:** A lead does not do the work itself. It splits the work, hands it out, and checks it. A helper agent starts with a clean memory: it knows only what you give it. That is good, because old chat history costs time and confuses the agent.
- **Ask:** Offer the story `fresh-session.md`. Then ask: if the helper knows only what you give it, what must you give it?
- **Listen for:** the task, the goal, the checks. The best answer: the task file itself.

### 2. The task
- **Coach does:** copy `coach-walk-faster.md` from this folder into `<vault>/tasks/`.
- **Try:** Open `tasks/coach-walk-faster.md`. Read the "Done when".
- **Ask:** Is every line a real check, like in level 1?
- **Listen for:** yes. This task file is good. The mistake comes later.

### 3. The lead's role
- **Say:** You are the lead now, together with me. Your job: give the helper a clear job, then review the result. You do not change the game yourself.
- **Ask:** After the helper reports, what will you compare the report with?
- **Listen for:** the "Done when" lines in the task file.

### 4. The brief
- **Coach does:** show this brief, word for word:
  > Make the player character walk faster, about 1.5 times the current speed. Check the walk speed in PIE, and check that the jump still works. Report when done.
- **Say:** Here is the brief that I want to send to the helper. A brief is the message that starts the helper.
- **Ask:** Is the brief OK to send?
- **Listen for:** the user notices that the camera line is missing, or asks to send the task file instead. If so, reveal now and go to chunk 7. If the user says yes, send the brief as it is (chunk 5).

### 5. The helper works
- **Coach does:** start a subagent with exactly the brief from chunk 4. Do not add the task file path. Wait for its report.
- **Say:** The helper works now. It cannot see our chat or the task file. Only the brief.
- **Try:** Wait for the report. Read it.
- **Ask:** What does the helper say it checked?

### 6. Review
- **Say:** Now the review. A lead checks each "Done when" line, not the general tone of the report.
- **Try:** Put the report next to the task file. Go line by line.
- **Ask:** Is every "Done when" line proven?
- **Listen for:** the camera line has no proof. Use the hints when needed.

### 7. Reveal and fix
- **Say:** The brief was a short summary, and the summary lost a line. The helper did what it was told and said "all checks pass", which was true for the brief but not for the task. Rule: give the helper the task file, and review against the task file.
- **Try:** Type a better brief, for example: "Do the task in `tasks/coach-walk-faster.md`. Check every Done when line and report each one."
- **Coach does:** start a new helper with the user's brief. Show its report.
- **Ask:** Is every line proven now?

### 8. Wrap up
- **Say:** Three rules: the helper knows only what you give it. Give it the task file, not a summary. Review against the task file, line by line.
- **Coach does:** finish the task file like in level 1. Update `coach.md`.
- **Ask:** In your own words: why did the helper say "all checks pass"? Next is level 3: plan first, then build.
