---
title: Double jump
status: todo
owner: coder
priority: 2
---

## Goal
The player can jump a second time while in the air.

## Why
More control in the air makes the jump pad level more fun.

## How
The player character class has a setting for the jump count. Change it in C++ and build the editor.

## Done when
- In PIE, pressing Space twice makes the character rise twice before it lands.
- Pressing Space a third time in the air does nothing.
- A normal single jump has the same height as before, within 5 percent.
