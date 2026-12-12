---
description: Run the firmware-reviewer subagent on the current diff
---

Run the `firmware-reviewer` subagent on the current changes.

1. Run `git status --short` and `git diff --stat` (plus `git diff --cached
   --stat`). If there are no uncommitted changes, use `git diff
   origin/main...HEAD --stat`. If that is empty too, say there is nothing to
   review and stop.
2. Launch the `firmware-reviewer` subagent via the Agent tool. Tell it which
   diff to review (the command from step 1 that had output) and pass along
   any focus the user gave: $ARGUMENTS
3. Relay its findings as returned (severity, `file:line`, fix). Do not fix
   anything unless the user asks.
