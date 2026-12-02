# One build at a time

**What happened:** In an earlier agent team, two members built the game at the same time on one computer. Some timing tests then failed, although the code was fine. The two builds took the processor from each other, and the tests ran too slowly. The team lost time on a bug that was not there.

**Why:** A build uses the whole computer. In Unreal, a C++ build also needs the editor closed, and one member can close the editor while another one tests in it.

**The rule:** Only one member writes code and builds at a time. Other members do work that needs no build.

**Question:** Two tasks are ready, both in C++. How do you plan them?
