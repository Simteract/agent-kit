---
title: Jump pad
status: todo
owner: coder
priority: 2
---

## Goal
A jump pad in the level. When the player steps on it, the player flies up.

## Why
The user wants a fun way to reach high places.

## Design
- Make a new C++ actor class `AJumpPad` with a box trigger and a flat mesh.
- On overlap with the player character, call `LaunchCharacter` with an upward velocity. Use the launch strength we agreed on.
- Place one jump pad in the main level, at the spot we discussed.
- Build the editor, then check it in PIE.

## Done when
- In PIE, the player walks onto the jump pad and rises higher than a normal jump.
- The player lands again without falling through the floor.
- A screenshot at the highest point is saved and looked at.
