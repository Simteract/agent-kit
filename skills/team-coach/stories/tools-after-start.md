# Tools come at the start

**What happened:** In the first test of this kit, the setup session registered the Unreal Editor tools. Then it wanted to use them for the final check, and it could not. The tools were not there for that session. A new session in the same folder had them at once.

**Why:** A Claude session loads its tools when it starts. A tool that is added later reaches only new sessions.

**The rule:** After a setup step that adds tools, start a new session. Start every member in the project folder, where the tools are registered.

**Question:** You add a new tool for the team. Which sessions can use it?
