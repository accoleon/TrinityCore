# Death Knight Blood and Frost against their reference players, raid finder Nek'zali (3470)

Slice i1716dk (branch slice/i1716dk, from bots 32cd86a875). bots.conf: Bot.Stage.SkipFinderItemLevel = 1,
Bot.Raid.Enabled = 1. worldserver.conf: Logger.spells.dk=2,Server, Logger.spells.dmgcalc=2,Server.
Staging: docs/evidence/i1716/remeasure5/{cx,cy,p,q}.stage (`stack.sh stage --suffix`), one wave per build,
four concurrent raids in waves B and C. Reference players: Frost = Qd8PDF6ZC7MtLWXG#22 DeathKnight-Frost 1
(52.5 k/s), Blood = YrXcwT3CxzbGtPQg#1 DeathKnight-Blood 1 (Thaedrel, 69.4 k/s).
Files: <wave>-<copy>-ref-players.{txt,json} = `telemetry i1716dk encounter N --ref CODE#FIGHT --players --stage <copy>.stage`.

## Causes

Frost (Deathbringer):
1. Reaper's Mark stacked too slowly. spell_dk_reapers_mark_aura counted only the Frost Strike hits as Shadowfrost under
   Dark Talons 436687, so Obliterate, Howling Blast, Frost Fever and Remorseless Winter hits added 1 stack. SimulationCraft
   (sc_death_knight.cpp, death_knight_action_t::impact): while Icy Talons is up with Dark Talons, every Frost or Shadow hit
   and Death Strike counts as Shadowfrost, so Bind in Darkness 440031 adds 2, or 4 on a critical strike. The reference kill
   shows the same: 83 applydebuffstack events over 5 marks that each reach 40 stacks (about 2.4 stacks per event), the mark
   exploding (436304) 3.5-9 s after the cast. Before: the mark ran out at about 25 stacks or the target died first; enc 9 of
   remeasure5 exploded 1 mark of 4 (90k). After: c-reapers-mark-stacking-sample.txt (+2/+4 per hit, 40 stacks in one GCD
   cycle), 5-6 explosions per Frost bot per kill and its trash (c-reapers-mark-counts.txt).
2. The mark did not travel when its target died (DB2 439843: "Reaper's Mark travels to an unmarked enemy nearby if the
   target dies"; SimulationCraft trigger_reapers_mark_death). Now the stacks and the time left move to the nearest unmarked
   enemy in combat within 20 yd of the dead target (DB2 gives no radius).
3. A stack refreshed the mark's 12 s duration (Aura::ModStackAmount refreshes): the mark now keeps its application time
   (SimulationCraft: refresh behaviour disabled).
   Exterminate rises with the explosions (each grants Exterminate 441378 effect 2 stacks).

Blood (San'layn):
4. Dancing Rune Weapon (2 min) was cast on the trash 13-35 s before the boss pull (wave B enc 7 -125.5/-35.0 s, enc 8
   -125.6/-13.4 s), so the first Gift of the San'layn window came 55-77 s into the kill and only one fit: Vampiric Strike
   12 and 7 casts vs 24. The rule now waits for `boss_fight` inside an instance (or the bot in danger). Wave C: Dancing Rune
   Weapon at 0.9 s and 92.9 s in both kills, Vampiric Strike 20 and 22. remeasure5 d-p 0.55 (Vampiric Strike 8) is the
   same pattern; the blood-sanlayn round's kills had no trash right before the pull.

## Before / after (damage k/s / reference player; kill length beside the band: Qd8 192.0-240.0 s, Yr 156.1-195.2 s)

| wave | build | copy | enc | kill s | band | targets | Frost k/s | ratio | Blood k/s | ratio |
|---|---|---|---|---|---|---|---|---|---|---|
| remeasure5 | 5dda60c47f | c-x (r) | 9 | 166.8 | faster | 16 | 38.7 | 0.74 | | |
| remeasure5 | 5dda60c47f | c-y (s) | 10 | 170.8 | faster | 16 | 41.9 | 0.80 | | |
| remeasure5 | 5dda60c47f | d-p | 3 | 159.6 | in band | 16 | | | 38.4 | 0.55 |
| remeasure5 | 5dda60c47f | d-q (r) | 8 | 151.8 | faster | 19 | | | 63.3 | 0.91 |
| A | fixes 1-2 | cx | 2 | 160.1 | faster | 16 | 54.7 | 1.04 | | |
| A | fixes 1-2 | p | 1 | 155.0 | faster | 18 | | | 69.6 | 1.00 |
| B | fixes 1-3 | cx-k | 6 | 173.5 | faster | | 49.2 | 0.94 | | |
| B | fixes 1-3 | cy-m | 5 | 170.4 | faster | 18 | 48.2 | 0.92 | | |
| B | fixes 1-3 | p-k | 7 | 149.7 | faster | 15 | | | 55.7 | 0.80 |
| B | fixes 1-3 | q-m | 8 | 148.2 | faster | 17 | | | 57.3 | 0.83 |
| C (final) | fixes 1-4 | cx-n | 15 | 164.6 | faster | 16 | 49.5 | 0.94 | | |
| C (final) | fixes 1-4 | cy-o | 16 | 165.7 | faster | 16 | 48.6 | 0.93 | | |
| C (final) | fixes 1-4 | p-n | 14 | 149.8 | faster | 20 | | | 58.8 | 0.85 |
| C (final) | fixes 1-4 | q-o | 17 | 147.8 | faster | 17 | | | 72.6 | 1.05 |

Final build: Frost 0.94 / 0.93 (median 0.935, worst 0.93); Blood 0.85 / 1.05 (median 0.95, worst 0.85). All 25 players,
0 deaths (c-closed-kill-lines.txt, kills.check / kills-check-output.txt). Encounters 3, 4, 9-13 are earlier waves' bots
queuing again (21-23 players, leftover state): not counted.

Per ability, final wave (ours / reference k/s): Frost cx-n Obliterate 10.27/12.20, Reaper's Mark 2.42/5.88 (3 casts / 5),
Exterminate 2.45/4.78, Howling Blast 7.08/4.28; Blood p-n Vampiric Strike 7.31/6.06, Death Strike 14.40/4.70 (the
reference row is the Rune Weapon's; the player's own hit is 108.1k, ours 86-106k per cast), Blood Boil 5.25/6.06.

## Open leads

- Frost Reaper's Mark 3 casts vs 5: the first cast goes on the trash before the pull (wave B enc 2 -30.8 s, enc 5 -19.5 s),
  so the boss gets the 2nd at 14-29 s; the reference casts at 2.1 s and every 46 s. Obliterate per hit 0.75-0.8 of the
  reference (dmgcalc: AP coefficient 1.163, mods Frozen Heart, Might of the Frozen Wastes, 1230301, 1265637; no missing
  modifier found yet). Frostwyrm's Fury 2 casts vs 3. Bind in Darkness 443532 uptime 100% vs 27%.
- Blood: active time 69-80% vs 99%, Anti-Magic Shell 0 vs 3 casts, Raise Dead 1 vs 2, 4pc 1296651 not implemented.
- Kills run faster than the band (target planner): ratios are k/s.
