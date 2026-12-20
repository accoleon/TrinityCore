# i1903by: Arms, Outlaw and Feral against the +24 reference at the first stand and over route pulls 1-10 (item 1903)

Base: `bots` ef211597822 (the i1903bw content). Staging: i1903bw's `den-key24.stage` / `den-key2.stage` as is, fresh
two-letter suffixes per wave (9 concurrent +24 parties and one +2 copy each), no GM command.

| wave | run_id | build | +24 | +2 | tables |
|---|---|---|---|---|---|
| baseline | i1903bw runs 5-6 | 9d0ba4e4cb8 / 9d82a94f4ac | 16 parties | - | `bw-baseline-stand24.txt` |
| 1 | 4 | dba6e48a2ae (Clearcasting spell_proc, Adrenaline Rush global cooldown, Roll the Bones / Keep It Rolling, Frantic Frenzy gather hold, Primal Wrath majority rule, Sudden Death Execute ahead of Cleave; the Prowl script not yet bound) | ba-bi | bj | `wave1-stand24.txt` |
| 2 | 6 | 084193bc63e (+ Slayer's Strike through Bladestorm and only in melee reach, Prowl 102547 script row, Frantic Frenzy only in melee reach, Primal Wrath and the boss Rake off `boss_missing_my_aura`) | ca-ci | cj | `wave23-stand24.txt`, `audit-w12/` (waves 1-2) |
| 3 | 6 | 084193bc63e (same as wave 2) | da-di | dj | `wave23-stand24.txt`, `audit-w23/` (waves 2-3) |
| 4 | 8 | 75a7d0d4db2 (+ Slayer's Dominance rolls on Execute's damage, Unhinged's Mortal Strikes and Fervor of Battle's Slam/Heroic Strike) | ea-ei | ej | `wave4-stand24.txt`, `audit-w4/` |

Readers (offline, both sides by one rule):
- `extract_by.py DB LABEL OUT.json [RUN,...]` - i1903-audit24's `extract_ours.py` plus the damage rows' crit flag, the tracked
  aura rows (`Combat.metrics.aura`, `Bot.EventLog.TrackedAuras`) and the first gather's stand time (chain 12 `stand`).
- `stand24.py OUT.txt OURS.json[:LABEL]...` - per ability for Arms, Outlaw and Feral over the stand window (ours stand to +30 s,
  the reference 31-61 s) and over the whole window (ours key start to the first wipe, the reference 0-125 s): casts per
  in-combat minute, hits per cast (all, and in the 1-s bins with 11+ targets), damage per hit, crit rate, damage per in-combat
  second; tracked aura uptime as the share of the player's own damage events with the aura up (the reference from each
  event's `buffs`); party damage into the stand per second (reference 7.17M/s over 31-61 s).
- `audit24.py OUTDIR OURS.json[:LABEL]...` - i1903-audit24's reader (per-spec damage per in-combat second, all seconds and
  the 7+-target seconds), now with our crit rate from the telemetry's crit flag.
- `stand_check.py DB RUN SUFFIX...` - i1903bw's stand reader (the +2 copies' stand and route pull 10).

Results and the open terms are in the run report of item 1903 (roadmap).
