# Run 49: melee and hunters take the Restless Amani near them; slows, stuns and grips on walking Amani (Nek'zali, raid finder wing 3316)

Slice `slice-i1385-r49`, based on `bots` ec91959235 (run 47). Two organic pulls, each a fresh roster staged after the
last restart, finder-formed, fresh instance. Roster: run 42's `wing1-hero.stage` (Hero track) under a fresh suffix with
the Balance druid seat Hrdruid taken by an Unholy death knight (the roster had none; stage library raid finder Unholy p50
gear stepped to Hero): `make_stage.py` -> `wing1-mv.stage` (pull 1), `wing1-mw.stage` (pull 2). `stage-library check`:
the one `role` finding every finder roster has. No Champion-track baseline is used; run 47 (`xk`, Champion track) is
the comparison the task names.

## Retail (Warcraft Logs, the playbook's 11 raid finder kills): `wcl-amani-cc.txt` (`wcl_amani_cc.py`)
- Casts at Restless Amani: Death Grip 8 (Blood 4, Unholy 2, Frost 2), Concussive Shot 3, Storm Bolt 2, Intimidating
  Shout 2, Hammer of Justice 3, Gorefiend's Grasp 1, Chains of Ice 1, Ice Nova 2, Intimidation 1: a few per kill.
- Debuffs on Restless Amani: mostly passive slows (Freezing 66, Earthbind 35, Crippling Poison 33, Chilled 30, Insidious
  Chill 43, Grip of the Dead 14), then Chains of Ice 13, Ursol's Vortex 9, Leg Sweep 6, Disable 6, Storm Bolt 4,
  Ice Nova 6, Shockwave 5, Typhoon 5.
- Immunities: `creature_template` 261509 `CreatureImmunitiesId` 0, `flags_extra` 0, every `StaticFlags` 0;
  Gravebound Advance 1287533 effect 0 absorbs school mask 126 (all magic, no physical). Stuns diminish on creatures
  (`DIMINISHING_STUN` is `DRTYPE_ALL`); slows and roots do not.

## Change
- `BotAI::EncounterSpreadPick`: the melee dealers and the hunters are dealers of the split. Each walking add, the first
  expected at the boss's home first, takes the casters it needs for its barrier (as before) and, separately, the melee
  and hunters nearest it within their reach plus a walk (melee 30 yd, hunters 12 yd past their range), up to 3, sized
  by the add's health over the time it has left. An add at 5% health or less is left to the casters (physical damage
  stops at its last point while the barrier holds). A melee or hunter dealer no add takes returns to the boss and
  leaves a barrier'd add it was fighting. The raid's rate on the boss is divided over all damage dealers (it holds the
  melee and hunters' damage). Tanks and healers are unchanged.
- Gates: `victim_slowed`, `victim_stun_dr`, pointer `walking_add_grip_target` (a barrier'd walking add within 30 yd
  that a grip lands at least 5 yd further from the home and that arrives within 8 s; none while a ranged or healer
  member stands within 10 yd of the bot, so a grip never lands an add on the ranged stand).
- Rotations (`dsl/native/`, migration `2026_12_09_18_characters_bot_rotation_walking_add_control.sql`): the walking-add
  slows skip a slowed add; the stuns (Hammer of Justice, Mighty Bash, new Storm Bolt on Arms/Fury, new Leg Sweep on
  Windwalker) wait for no stun diminishing; Death Grip on `walking_add_grip_target` (Blood, Frost, Unholy); Chains of Ice
  on the walking add a Frost or Unholy death knight fights. Compiling needs `dsl_vocab.patch` (the three gates in
  `tools/rotation-dsl/dsl_vocab.py`).

## Result

| | run 47 | pull 1 (`mv`, melee walk 15 yd) | pull 2 (`mw`, melee walk 30 yd) |
|---|---|---|---|
| kill | 298.3 s | 302.3 s | 285.1 s |
| Restless Amani at the well | 0 | 0 | 0 |
| Amani damage share ranged / melee / pet / tank / healer (retail 46.2 / 24.3 / 13.1 / 5.4 / 2.8) | 65.3 / 17.0 / 7.4 / 4.1 / 6.2 | 69.5 / 16.3 / 7.7 / 3.2 / 3.4 | 64.7 / 17.0 / 9.7 / 4.8 / 3.9 |
| crowd control cast at Amani | Roots 19, Curse of Exhaustion 16, Hamstring 1 | Roots 19, Curse 8, Storm Bolt 2, Hammer of Justice 1 | Roots 7, Curse 7, Storm Bolt 2 |
| Death Grip at Amani | 0 | 0 | 0 |

- The barrier breaks 26-66 yd from the well (pull 1) and 30.5-64.3 yd (pull 2), far out where the casters meet the add;
  the melee stand 10 yd from the well. A melee dealer takes an add only within its walk: 5 `physical_share` picks by
  melee in pull 1, 7 in pull 2 (Hrwarrmw 5, Andersmw 2); the hunters take most of them (Gregory and Kevyn 19 in pull 1,
  25 in pull 2). The melee share stays at run 47's 17%: it is the broken Amani that walk in after their barrier breaks.
- No barrier'd Amani came closer than 30 yd to the well, so `walking_add_grip_target` never had an add to pull back:
  0 Death Grips is the gate's answer, not a refusal.
- Hamstring, Concussive Shot, Slow, Frost Shock, Disable and Chains of Ice cast 0 times though their bots took walking
  adds (Storm Bolt, the rule after Hamstring on Fury, fired): either `knows()` is false in the default talent builds or
  `victim_slowed` held (Curse of Exhaustion on the add). Not traced in this run.

## Files
| file | what |
|---|---|
| `wing1-mv.stage`, `wing1-mw.stage`, `make_stage.py` | the rosters |
| `pull-encounter-1.txt`/`.json`, `pull-encounter-2.txt`/`.json` | encounter reports with the Warcraft Logs reference |
| `pull-notes-1.txt`, `pull-notes-2.txt` | run 32's `pull_notes.py` (stages, Amani at the well, cooldowns) |
| `amani-share-encounter-1.txt`, `amani-share-encounter-2.txt`, `amani-share-run47-encounter-1.txt` (`amani_share.py`) | Amani damage by role against retail, crowd control casts |
| `wcl-amani-cc.txt` (`wcl_amani_cc.py`) | retail casts and debuffs on Restless Amani |
| `dsl/native/`, `dsl_vocab.patch` | the changed rotations, the compiler vocabulary they need |
