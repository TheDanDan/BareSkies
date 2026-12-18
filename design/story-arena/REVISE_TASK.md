# Round 4a: revise a selected prototype

The owner reviewed the three prototypes and chose **P_A (The Relief Watch)** and **P_C (The Last Bell of the Held Sky)**
for another round. P_B (A Bell for Evening) was not chosen, but treat it as a parts bin you may steal from.
All paths are relative to `design/story-arena/` in the repo. Do not edit code or any file except your output.

## Read
- `BRIEF.md` and `JUDGING.md`
- Your prototype: `round3/P_A.md` or `round3/P_C.md` (named in your task)
- The other two prototypes, `round3/P_A.md`, `round3/P_B.md`, `round3/P_C.md`, to borrow from
- All three judge verdicts: `round3/verdict_sol.md`, `round3/verdict_terra.md`, `round3/verdict_sonnet.md`.
  Each verdict has a scores section, a weaknesses section and a revisions section for every prototype. Address every
  deal-breaker and every weakness raised by two or more judges. Address the rest where they make the design better.

## Facts from the code (verify if unsure)
- Islands in the Nether phase generate no iron, coal, copper or diamond ore (`src/world.c`).
- The Sky Ruins arch and the World Tree's giant tree stop generating when their island changes phase (around `src/world.c:854`).
- Player inventory is cleared on disconnect (README); a multi-session 3–4 h game needs a fix.
- `init_layout()` (around `src/world.c:514`) decides which island types every world has.

## Rules for the revision
- **Keep the identity** the owner chose. A stays the big set-piece story of Wick and the relief watch. C stays the
  story of the frightened guardian who froze the sky, and of changing a relationship rather than killing a god.
  You may make deep changes underneath.
- **Fix every soft-lock.** Walk through the critical path for every possible refuge or sanctuary choice and every
  seed `init_layout()` can produce, and say how each case works.
- **Make it more fun.** Each act needs a set-piece, and each crossing needs a choice. Cut anything that is a chore.
- **Keep it buildable.** It must still fit the hardware and constraints in `BRIEF.md`; cut scope where the judges flagged risk.
- The design must answer all 12 deliverables in `BRIEF.md` for a 3–4 hour playthrough.
- **Don't name the author or model anywhere in the file.** It will be judged blind.

## Output
Write the revised design to the path in your task. Begin it with a **changelog** of 10–25 lines listing what
changed and which verdict point each change answers. Then write the full design, 3,500–6,000 words. Reply with
the path and a 3-line summary.
