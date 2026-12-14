# Item 1716: raid buffs and consumables at the pull (Nek'zali the Soulcoiler 3470, raid finder)

Slice i1716rb. Rosters: p/q (before, build a2b8098427) and u/v, w/x (after, build dc3b49677f) are the
YrXcwT3CxzbGtPQg#1 roster (remeasure3 p.stage) with the bot names' last letter changed; two concurrent raids per
wave, 25 seated each.

- `reference-pull-auras.txt` - Warcraft Logs CombatantInfo auras at the pull per player, both references
  (`scripts/ci.py`: events dataType CombatantInfo through tools/lib/wcl.py).
- `bots-pull-auras-before.txt` - our bots' raid buff auras over the pull (encounter_aura), before the fix: all 50
  bots carry all seven (Arcane Intellect, Mark of the Wild, Battle Shout, Skyfury, Power Word: Fortitude,
  Devotion Aura, Fury of the Dead) for the whole fight.
- `buff-table-p-before.txt` - per reference player: raid buffs, stat sheet (reference / bot `.bots stats` after the
  kill), consumables (`scripts/cmp.py`).
- `pq.stage` - the before staging; `pqf.stage` adds `.bots give <bot> <flask> 1` for each bot whose reference player
  had a flask at the pull (`scripts/flasklines.py`); `uv.stage`, `wx.stage` are pqf.stage with fresh bot names
  (re-staging the same names after a restart left them in their old finder groups).
- `before-e1-p-*`, `before-e2-q-*`, `after-e6-u-*`, `after-e5-v-*`, `after-e8-w-*`, `after-e7-x-*` -
  `telemetry i1716rb encounter N --ref YrXcwT3CxzbGtPQg#1 --players --stage <roster>.stage`; `*.json` the
  `--json` of each pull.
- `summary.txt` - `scripts/summarize.py`: per-spec ratio per kill, the median across specs, Fire Pyroblast and
  Elemental Lava Burst per cast.
