# The dialog that froze the tools

**What happened:** In the company's Unreal projects, agents drive the editor through tools. Sometimes a dialog opened in the editor: "Save changes?" or a shader error. From then on, every tool call waited and nothing came back. The agent could not see the dialog and could not click it.

**Why:** A dialog stops the editor's main loop until someone answers it. The agent tools run in that same loop.

**The rule:** When an agent says the editor does not answer, look at the editor for a dialog. Click it away yourself, then tell the agent to continue. Save your own work before an agent closes the editor.

**Question:** An agent reports "the editor tools time out". What is the first thing you check?
