# Fresh session for a new task

**What happened:** In an earlier agent team, members kept one long session for many tasks. Each new task came on top of the old ones. The agents mixed up old and new details, and every turn got slower and more expensive, because the agent re-reads the whole conversation each time.

**Why:** A session carries all of its history. Old tasks are noise for a new task, and the noise costs tokens on every turn.

**The rule:** A new task gets a fresh session. A follow-up on the same task (a review fix, an extra check) continues the old session. The vault and the task file hold everything the fresh session needs.

**Question:** The lead finds a small bug in a task that a member just finished. Fresh session or the same one?
