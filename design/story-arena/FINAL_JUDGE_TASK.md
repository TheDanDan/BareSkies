# Final judging: pick the winner

All paths are relative to `design/story-arena/` in the repo. Do not edit code or any file except your output.

Two finalists, labelled blind as **F1** (`round5/F1.md`) and **F2** (`round5/F2.md`). Read `BRIEF.md`,
`JUDGING.md` and both finalists in full. Check feasibility claims against the code where useful
(`src/world.c`, `src/server.c`, `src/survival.c`, `src/inventory.c`, `README.md`).

## Owner requirements (score against these on top of the rubric)
- **Fully playable and fun solo**, with no multiplayer-only gates.
- **Bosses and hard mobs can't be cheesed.** Try to break each boss yourself: pillaring, digging,
  walling it off, abusing the void or arena edge, abusing the tether or hook, leashing or resetting, dying
  on purpose, disconnecting, exploiting multiplayer scaling, or finding a safe spot. List any exploit the
  design misses.
- 3–4 hours, and buildable on the Pico.
- **Ready for the mob and boss AI to be built.** A programmer will build the mobs and the boss AI first,
  straight from the winner's sections 8 and 11. Judge whether the numbers and rules there are complete enough.

## Output: `round5/judge_<you>.md`
1. Rubric scores for F1 and F2 (1–10 per criterion, with a reason), weighted totals out of 160, and
   pass, partial or fail on each owner requirement.
2. The exploits each design still allows, with your fix for each.
3. **Your verdict:** the winner and why, in one paragraph.
4. For the winner, a **mob and AI build spec addendum**: the gaps a programmer would hit when building
   the mobs and boss AI from sections 8 and 11, each with your exact proposed numbers or rules so nothing
   is left to guess. Include a suggested build order and a test plan:
   - the PC simulator for tuning the boss scorer's weights
   - win-rate targets for solo and groups
   - automated cheese tests
   - on-device checks on the Pico

Reply with the path and your winner on one line.
