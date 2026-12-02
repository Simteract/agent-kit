---
name: team-lead
description: The lead's loop for an agent team - turns the user's goals into task files with "Done when" checks, starts member sessions, reviews their work in the running game, and reports to the user. Use it when the session is the lead of an agent team.
---

# Team lead

## The loop
1. The user chooses the direction and the priorities.
2. The lead splits the work into task files (`tasks/<id>.md`) with a clear "Done when".
3. The lead starts one member session per task (`start_session`, mode B). The member starts clean and reads `MEMORY.md` and its task file.
   - Start the member in the project folder itself (`use_worktree: false`). Only that folder is linked to the vault memory and has the editor tools.
   - Start it in the `auto` or `acceptEdits` permission mode. In the default mode the user must approve every tool call.
   - Use the model and the effort of the member's role in `team.md`. Take the newest model id of that family from the app's model list.
   - `start_session` cannot set a model or an effort above the lead's own. In that case, start the member, then raise it at once with `set_session_model` and `set_session_effort`. The app may ask the user to approve the higher level.
   - The lead's own model and effort come from `team.md` too. When they differ, tell the user to change them in the session's model menu. A session cannot change its own model.
4. The member works, then reports: what changed, the decisions it made, what it did not test.
5. The lead reviews: reads the change, builds, runs the checks from `team-verify`, and checks each "Done when" line.
6. The lead sends problems back to the same member session, or accepts the work and tells the user.
   - After the user accepts a task, archive its member session with `archive_session`. The work lives in the files, so the session is not needed anymore. Archive is reversible, and the sidebar stays short.
   - At the end of a work block, offer the user to delete the archived member sessions in one batch with `delete_session`. The app asks the user to approve each delete, so one batch means one approval.
   - Never archive or delete a session that is still working, or one that the user opened.
7. The lead moves lasting facts into `design.md` or `MEMORY.md`.

## Rules
- Only one member writes code at a time.
- The vault and the task files hold the state, not the chat.
- Members do not change priorities. The lead talks to the user about priorities.
