# i1903bs: rotation, cone facing and telemetry fixes from the offline +24 audit (item 1903)

Base: `bots` ac7e51d217c. Audit: `audit/` (copy of the root `docs/evidence/i1903-audit24/` .md files and its readers
`extract_ours.py`, `audit24.py`, `bands.py`). Reference: Warcraft Logs `Rq8vjW6TXLaMwYPA#1`, route pulls 1-10 (0-125 s).

Check: `den-key24.stage` (i1903bm's +24 party plus the reference's consumables), concurrent copies
(`./stack.sh stage i1903bs den-key24.stage --suffix X`), no GM command after the stage; each party from its key start to
its first wipe (route pulls 8-10). Wave 1 = run 3, parties a-d (build 8c4929b43f8); wave 2 = run 4, parties e-h (the
same build with 2c849c76f12's Tricks of the Trade and Prowl rows). The final Prowl gate (`last_cast_spell_id == 102543`)
is compiled and loaded, not run. Raw telemetry: `RAW-WINDOWS.md`.

Readers: `audit/extract_ours.py DB LABEL OUT.json`, `audit/audit24.py OUTDIR OUT.json:LABEL` (the audit's tables:
`pooled/abilities-<spec>.txt` all 8 parties, `run4/` parties e-h), `readers/rows.py OUTDIR` (the changed rows:
`rows-pooled.txt`, `rows-run4.txt`, `rows-w1.txt`), `readers/check_new_rows.py DB PARTIES.json` (cone facing, crit,
tracked aura uptime: `check-new-rows.txt`), `readers/cone_actual.py DB` (the cone facing's predicted struck count against
the damage rows: `cone-actual.txt`), `readers/feral_gaps.py DB` (`feral-cast-gaps.txt`).

Casts per in-combat minute, reference / before (the audit, i1903bm) / after (pooled 8 parties); "7+" = the 1-s bins with
7 or more targets damaged (ours 64-103 s per spec pooled, the reference 70-82 s). Our parties fight smaller packs than
the reference (route pulls not chained), so the all-seconds rows of AoE rules stay below the reference.

| spec | row | reference | before | after |
|---|---|---|---|---|
| Arms | Cleave at 7+ | 18.9 | 9.2 | 15.5 |
| Arms | Heroic Strike + Slam at 7+ | 0.9 | 7.7 | 0.9 |
| Arms | Overpower at 7+ | 10.3 | 4.1 | 10.9 |
| Arms | Execute at 7+ | 18.9 | 9.7 | 13.6 |
| Arms | Bladestorm, all seconds | 2.4 | 1.4 | 1.6 |
| Feral | Ferocious Bite at 7+ | 15.8 | 4.6 | 8.4 |
| Feral | Primal Wrath at 7+ | 7.5 | 13.1 | 12.2 |
| Feral | Rake at 7+ | 10.8 | 7.4 | 12.2 |
| Feral | Prowl (run 4, before the last gate) | 0.6 | 0 | 3.9 |
| Outlaw | Blade Rush, all seconds | 4.7 | 2.3 | 3.1 |
| Outlaw | Keep It Rolling / Roll the Bones | 1.1 / 1.1 | 0.5 / 2.3 | 0.6 / 2.3 |
| Outlaw | Tricks of the Trade (run 4) | 1.1 | 0 | 1.2 |
| Brewmaster | Celestial Infusion | 3.3 | 2.0 | 2.0 |
| Brewmaster | Touch of Death | 0.6 | 0.5 | 0.6 |
| Restoration | Unleash Life | 2.3 | 0 | 2.6 |
| Restoration | Chain Heal / Healing Wave + Healing Surge | 9.1 / 10.2 | 2.15 / 16.4 | 2.1 / 18.9 |
| Restoration | Healing Stream Totem | 2.8 | 1.2 | 4.2 |

Findings that the rotation cannot fix (spell or cooldown side):
- Celestial Infusion: our casts are 23-52 s apart (p10-p90, median 37 s; 55 intervals, wave 1), the reference's 10-13 s in
  packs: the charge's recovery (DB2 ChargeCategory 2293: 1 charge, 90 s) is the limit, not the rows.
- Roll the Bones follows Keep It Rolling: each roll lasts 30 s; Keep It Rolling (DB2 360 s cooldown) is ready 0.6 a minute
  against the reference's 1.1, so the bot rolls 2.3 a minute.
- Prowl: retail removes 252071 when Prowl is used (uptime 5.0% against Incarnation's 28.8%); ours keeps it for the whole
  Incarnation (33% = Incarnation's), so Prowl (6 s cooldown) was recast every 6 s; the row now fires only right after
  Incarnation.
- Tricks of the Trade: the rogue knows 57934, which resolves to 1224098 when cast (the telemetry logs 1224098).
- Restoration Chain Heal stays low because one member at a time is under 95% in our small packs (the rows ask two).

Cone facing (`cone-actual.txt`, struck = distinct targets in the spell's damage rows within 600 ms): at 7+ enemies in
reach Cleave strikes 8.3-9.0 of 9.1-10 (0.91), Blackout Kick's Overwhelming Force 7.0-8.8 of 9.6-10.5, Tiger Palm's
8.8-9.6 of 10.4-12, Breath of Fire 5.8-7.8 of 9.4-10.5; the turn (`turned`) moves the predicted share 0.91 -> 0.93
(Cleave), 0.62 -> 0.73 (Blackout Kick), 0.74 -> 0.81 (Tiger Palm), 0.63 -> 0.70 (Breath of Fire) in the pooled 7+ casts
(`check-new-rows.txt`); the predicted counts equal the damage rows' within 0.25.

Feral cast gaps (`feral-cast-gaps.txt`): 16.3% of in-combat cast intervals are 1.75 s or more before, 14.4% after. The
largest part (0.57 of the excess gap time before) ends with a cast that starts at its Energy cost: Energy, not movement.
Clearcasting 135700 is up 11% (reference 37%), Sudden Ambush 1244483 6% (18.7%), Apex Predator's Craving 391882 3% (13.5%),
Frantic Momentum 391876 47% (56.9%), Halazzi's Fury 1301600 37% (55.6%): the proc and Energy side. The movement part was a
cycle: the melee posture walked the druid behind its target into Rotten Ground 1297701 and the hazard escape walked it out
(`take_spot_behind`, `avoid hazard ground`); a melee bot in reach now keeps its spot while the behind spot is in the ground
hazard it just left (299 `behind_in_hazard` rows), and the gaps holding that cycle fell from 0.20 to 0.13 of the excess.
