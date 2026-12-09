# Raw windows of run 33 (Elemental Shaman summons, Devastation Eternity Surge; slice i1385aq)

The raw logs stay out of the tree. Each file below is in `stacks/evidence-archive-2026-12-09/docs/evidence/i1385/run33-elemental-devastation/`.

| file | md5 | what |
|---|---|---|
| boot-pull-Server.log | 39594680383e22b6138df5c07ab4422b | binary 69bb628ddde4: encounter 1 (Nek'zali, raid finder, instance 1, wipe 679.6 s) open and close lines |
| boot-pull-Bots.log | 8478263705e7cb23b6c0b76611cb191e | the same boot's current bot log (the earlier rotations of this boot are not kept) |
| bots-events.sqlite | b99af16290404c85a6d78c160a00dab5 | every boot's bot events: the dummy windows (dummy_mix_summons.py; Kozalaq / Argyllqd before, Kozalar / Argyllar / Argyllat after) and the summon events (`Combat summon ancestor_called` / `ancestor_final_calling`) |

Files in this set: `dummy-before.txt` / `dummy-after.txt` (dummy_mix_summons.py over 180 s at the Raider's Training Dummy, spawn
850249), `dummy-shares.txt` (the shares against the Warcraft Logs reference and the damage per hit against the tooltip),
`pull-encounter-1.txt|json` (`telemetry i1385aq encounter 1 --wcl`), `pull-encounter-1-argyllqx.txt` /
`pull-encounter-1-kozalqx.txt` (`--player X --top 40` spell rows), the stage files (`dummy*.stage`, `wing1-qx.stage`).
