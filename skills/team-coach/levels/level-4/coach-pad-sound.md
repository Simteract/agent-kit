---
title: Jump pad sound
status: todo
owner: coder
priority: 3
---

## Goal
The jump pad plays a sound when it launches the player.

## Why
The user wants feedback when the pad fires.

## How
Add a sound property to `AJumpPad` in C++ and play it at the pad when it launches the player. Use any short sound from the engine content or the template content. Write one log line each time the pad plays the sound, so the check can see it. Build the editor.

## Depends on
`coach-jump-pad` (level 3).

## Done when
- In PIE, the Output Log shows exactly one sound log line each time the player steps on the pad.
- No sound log line appears when nothing touches the pad for 10 seconds.
- The launch height is the same as before the change, within 5 percent.
