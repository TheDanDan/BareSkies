# Round 4b: workshop both finalists

You are back in the BareSkies design arena as a workshop critic. The owner picked two finalists, each revised once:
- `round4/A_v2.md`: **The Relief Watch**
- `round4/C_v2.md`: **The Last Bell of the Held Sky**

All paths are relative to `design/story-arena/` in the repo. Do not edit code or any file except your output.
Read `BRIEF.md` and both finalists in full. You may check claims against `src/world.c`, `src/server.c`, `src/survival.c`, `src/inventory.c` and `README.md`.

**Owner requirement (new): the game must be fully playable and fun solo.** Every mechanic, puzzle, ritual
step and boss phase must work for one player alone with no multiplayer-only gates, and must not be noticeably worse
solo. Co-op may add moments, but it must never be required. Flag every place where a design leans on a second player.

**Owner requirement (new): bosses and hard mobs must not be cheesable.** Hunt for exploits like a speedrunner
and list each one with its fix. Check at least the following:
- pillaring up or digging down out of reach
- bridging or boxing yourself in, and placing blocks to wall the boss off
- abusing the arena lip or the void return to reset or kite
- the tether or hook pulling you out of danger or onto unreachable perches
- luring the boss onto terrain it can't path, or making it fall into the void
- leaving range to reset its health
- dying on purpose to respawn with full health while the fight keeps its progress
- pausing, disconnecting or rejoining to escape an attack
- invincibility frames or knockback stun-locks
- trivially spamming the parry or stagger window
- standing in a guaranteed safe spot during the final phase
- multiplayer scaling being abused (for example a second player joining just to lower damage)
- anything that lets a player win without engaging the telegraphs
Each fix must stay fair and readable for an honest solo player.

Your aim is to make **both** designs as good as possible. Don't pick a winner. Be concrete: name the exact
section, beat, number or recipe you would change, and give the replacement.

## For each finalist, write:
1. **Paper playtest.** Walk through a first-time solo run minute by minute, with times, from first join to
   the credits. Note every point where you would be bored, lost, stuck or frustrated, and every point where you would grin.
   Then do a shorter walkthrough for a group of 3 friends.
2. **Soft-lock and edge-case hunt.** Check every refuge choice, a seed missing optional types, full hotbars,
   disconnects mid-ritual, death during the boss, a player joining late, and the Nether phase having no ores.
2b. **Cheese audit.** Give every exploit you can find against the boss and the hard mobs, each with its fix (see the owner requirement above).
3. **Pacing check.** Does the real time add up to 3–4 hours? Which act is too long or too short?
4. **Top 5 fixes**, in priority order, each with the exact change.
5. **Two bold ideas** that would raise the ceiling: a moment players would tell their friends about.
   Keep both within the hardware limits and give each a cost (S/M/L).
6. **What to protect.** The 3 things the next revision must not cut.

Your lens (from your round-1 entry) is in your task. Apply it hardest, but cover everything.

Write your output to `round4/workshop/<your id>.md`, 1,500–3,000 words. Reply with the path and your single most important fix for each finalist.
