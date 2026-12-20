# i1903u: consumables before the key (item 1903)

Base: slice/i1903q lineage (tree 6e80d8cf45d9). Stage: `den-key2.stage` (this directory: i1903l's plus per bot an augment rune 259085
and a Hearty dish 242755), 1 copy, read with `bots stats <bot>` after the prep used the items. Reference: Rq8vjW6TXLaMwYPA#1
(`wcl-ref buffs 12825 --difficulty mythic+ --ref 'Rq8vjW6TXLaMwYPA#1'`).

## Aura table (100 % uptime auras of the reference players, minus Devastating Power / class auras)

| aura | reference | ours before | ours now |
|---|---|---|---|
| Flask (1235057 / 1235108 / 1235110) | all 5 | present (stage gives the flask, UsePrePullFlask) | present |
| Battle Shout 6673, Mark of the Wild 1126 | all 5 | present (raid buff prep) | present (cast after the consumables; absent in the first seconds) |
| Skyfury 462854 | 4 of 5 | absent: the Restoration shaman never casts it in the run | absent (not changed; Next 2) |
| Hearty Well Fed 1285644 | 4 of 5 | absent (no food path: dish spells trigger "Become Well Fed" 1219179, not classified as food, no core handling) | applied; the aura's effects 8/9/10 carry amount 0 (no stat) |
| Void-Touched augment rune 1264426 | 2 of 5 (Outlaw, Restoration) | absent | applied on all 5, +25 primary stat (effect scales 0.1915 x scaling class -1) |

Stat per aura on our side: Void-Touched +25 primary; Hearty Well Fed 0 (DB2 gives effects 9/10 (stat, misc 2 / -2) neither base points nor
coefficient); Skyfury +2 % mastery by its effect 0 (aura 318, base points 2); Battle Shout 5 % attack power (present).

## Stats at prep complete (copy c, before = copy a with the stage of i1903l)

| bot | AP/SP before | AP/SP now | reference (ref-ap-at-cast) | now/reference |
|---|---|---|---|---|
| Outlaw | 3780 | 3751 | 4080 | 0.92 |
| Brewmaster | 4671 | 4666 | 5733 | 0.81 (reads before Battle Shout) |
| Feral | - | 3642 | 4028 | 0.90 |
| Arms | - | 4277 | 4657 | 0.92 |
| Restoration SP | 3727 (i1903q) | 3699 | 3911 | 0.95 |

The target (within 2 %) is not met: the consumables the reference carries add about 25 primary stat; the 8-13 % gap is elsewhere (below).

## Changes

- `BotConsumables`: categories `well_fed` (a dish whose periodic aura triggers 1219179) and `augment_rune` (consumable subclass Other with a
  timed MOD_STAT aura); `UsePrePullConsumables` (rune, dish, flask in that order, each only when its aura is missing) replaces
  `UsePrePullFlask` in the dungeon prep. The choice per spec is the stage's bag (data), as for the flask.
- `spell_gen_become_well_fed` (spell_generic.cpp, world SQL `2026_12_19_09_world_become_well_fed`): a Hearty dish casts Hearty Well Fed 1285644.

## Next

1. Hearty Well Fed's stat: effects 9 (misc 2) and 10 (misc -2) have amount 0; find where retail takes the amount (a hotfix row or a
   spell-scaling table the DB2 reader misses) and give it; the reference primary stat is the check.
2. Skyfury: the Restoration shaman never casts 462854 (the raid-buff prep treats it as castable only when a bot HasSpell it).
3. The remaining 8-13 % of attack power is the primary-stat shortfall of i1903l's gear table (3-7 %) plus the reference's trinket procs:
   compare per-slot item stats (bonus ids 13335/13848 scaling) against `wcl-ref players`.
4. No archive: the telemetry file is an intermediate (runs 1-3, not the final copy); no boss fight was run.
