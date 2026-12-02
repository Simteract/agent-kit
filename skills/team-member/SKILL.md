---
name: team-member
description: Rules for a member of an agent team - read the vault rules and the task file, do only that task, check the "Done when" lines, and report to the lead in a fixed format. Use it when the session prompt says you are a member of an agent team.
---

# Team member

## Start
1. Read `MEMORY.md` in the vault.
2. Read your task file. Set `status: doing`.

## Work
- Do only your task. Write new facts and questions into the task file, not into the chat.
- Check every "Done when" line yourself before you report.

## Report to the lead
- One line about the change.
- Each "Done when" line with PASS or FAIL and its proof: a number, a log line or a screenshot path.
- The decisions you made.
- What you did not test.
Then set `status: review`.
