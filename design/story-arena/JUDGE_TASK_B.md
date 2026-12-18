# Judge task, stage B: score the three prototypes

All paths are relative to `design/story-arena/` in the repo. Do not edit code or any file except your output.

The three judges each wrote one prototype from the five round-1 entries. The prototypes are now
labelled **P_A, P_B and P_C** (`round3/P_A.md`, `round3/P_B.md`, `round3/P_C.md`) so they can be
scored blind. One of them may be yours. Score it exactly as harshly as the others, and don't try to
work out who wrote which. Don't read `round3/.key`.

Read `BRIEF.md`, `JUDGING.md` and all three prototypes in full.

## Facts found in the code during stage A (check them yourself if you doubt them)
- Islands in the Nether phase generate **no iron, coal, copper or diamond ore**. A design that needs those ores after the ritual can soft-lock unless it adds a rule.
- The Sky Ruins arch and the World Tree's giant tree **stop generating once their island changes phase**
  (`src/world.c`, around line 854), unless that island is the one where the ritual happens.
- Player inventory is currently **cleared on disconnect** (README). A 3–4 hour, multi-session game needs a fix.
- Per-island phase bytes already exist and are saved with the world.

## Output: `round3/verdict_<you>.md`
1. For each prototype: rubric scores (1–10, with a one-line reason each), the weighted total out of 160,
   any deal-breakers, its 3 best ideas and its 3 biggest weaknesses.
2. A ranking of P_A, P_B and P_C, with a paragraph explaining why the winner wins.
3. For each prototype: **the concrete revisions** that would make it the best version of itself in the
   next workshop round (keep to the 5–8 most important), plus any idea from the other two prototypes it should steal.
4. A one-paragraph pitch per prototype, written for the owner, who will pick 2 of the 3. Describe it as
   they would experience it in play. Keep it to 80 words or fewer, with no rubric language.

When done, reply with the path and your ranking on one line.
