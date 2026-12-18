# Round 4c: final revision

All paths are relative to `design/story-arena/` in the repo. Do not edit code or any file except your output.

You revised this finalist once already (`round4/A_v2.md` or `round4/C_v2.md`, named in your task). Five
workshop critics have now playtested it on paper. Read `BRIEF.md`, your v2, the other finalist's v2 (borrow freely),
and all five workshop files in `round4/workshop/` (T1, T2, T3, S1, S2). Each file covers both finalists, so read
the sections about yours closely.

## Owner requirements (non-negotiable)
1. **Fully playable and fun solo.** No multiplayer-only gates. Solo must not be noticeably worse than co-op.
2. **Bosses and hard mobs must not be cheesable.** Fix every exploit the workshop found and add a
   **Cheese audit** section with a table: exploit → fix → why the fix stays fair for an honest solo player.
3. 3–4 hours for a first-time solo player, with a believable time budget.
4. Everything else in `BRIEF.md` (vanilla client, tiny hardware, a few bytes of story state, owner preferences).

## What to do
- Apply every fix that two or more critics raised, and every soft-lock or cheese fix any critic raised.
  Use judgment on the rest, and protect what the critics said must be protected.
- Adopt at most **two** of the critics' bold ideas, the ones that best raise the ceiling within the hardware budget.
- Make sections 8 (mobs and boss) and 11 (server rules) **implementation-ready**, because a programmer will build
  the mobs and boss AI straight from this file. For every mob and every boss attack give exact numbers:
  HP, damage, speeds, ranges, windup and recovery times, cooldowns, spawn rules and caps, the target-selection rules,
  the boss AI scorer's features and action list, the arena geometry and the leash and reset rules.
- Don't name the author or model anywhere in the file. It will be judged blind.

## Output
Write `round5/<A|C>_final.md` (path in your task). Start with a changelog of 10–30 lines answering the workshop,
with each line naming the critic it answers. Then write the full design, 4,000–7,000 words, covering all 12 `BRIEF.md`
deliverables plus the cheese audit. Reply with the path and a 3-line summary.
