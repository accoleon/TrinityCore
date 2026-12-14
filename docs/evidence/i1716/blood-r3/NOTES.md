# Blood round 3: the Blood tank's lost active time on raid finder Nek'zali (3470), against Thaedrel (YrXcwT3CxzbGtPQg#1)

Slice i1716bl2 (branch slice/i1716bl2, from bots 266e12e344). bots.conf: Bot.Stage.SkipFinderItemLevel = 1,
Bot.Raid.Enabled = 1. Staging: docs/evidence/i1716/remeasure6/p.stage and cx.stage (wave A), the same files with
`stack.sh stage --suffix w` (wave B: p-w.stage, cx-w.stage, copied here). Before = remeasure6 on slice i1716m7
(same p/q rosters, bots b120c46aeb), read from its bots-events.sqlite.

## Where the active time went (before, remeasure6)

Blood `active_ms` 107.4 s of 145.6 s (enc 7, p re-pull) and 107.4 s of 145.2 s (enc 6, q re-pull); the reference 155.0 s
of 156.1 s. The `Combat.metrics.idle_gap` rows (gaps over 1 s) sum to 33.9 s (enc 7) and 32.8 s (enc 6): the idle time
is positional, not rune or Runic Power starvation (gaps while in melee reach are rare; the rest is gaps under 1 s).
By cause, enc 7 / enc 6:
- Tank stand out of reach of a boss that does not come: 15.1 s / 7.9 s. Nek'zali goes back to her home (the Soulcoil
  Well centre, `boss_no_go_yd` 0) with no victim from the Ritual of Awakening (Intermission) until the Echoes of Jawae
  come ~11 s later, and stays in place while casting Invoke (5 s) in Stage Two. `UpdateEncounterTankStand` kept the tank
  at its stand spot 21.5 yd from the centre (`stand kind=tank spot_yd 1.5 in_reach false`, `not_cast gate out_of_range`
  for Heart Strike / Death Strike at 21.5 yd). The reference Blood keeps hitting Nek'zali from the Ritual (41 s) until the
  Echoes (60 s): 8 + 6 damage events in the 40-60 s buckets (`wcl-ref events 3470 --ref YrXcwT3CxzbGtPQg#1`).
- Possession Barrage walk-out (the boss's target walks 30 yd out for ~10 s): 8.3 s / 7.5 s. The reference's barrage hit
  the Guardian (`wcl-ref events --ability 1284103`: applydebuff on Druid-Guardian#20); whoever holds her at 28 s gets it.
  Not changed (the guide's mechanic).
- Walk between the two Echoes of Jawae (~95 yd apart) and back to the boss at Stage Two: 4-6 s; the reference shows the
  same walk (1 damage event in its 90-100 s bucket).

## Fix

src/server/game/Bots/BotAI.cpp `BotAI::UpdateEncounterTankStand`: a boss that is not on this tank, or is rooted or
casting out of the tank's melee reach, is fought from the melee spot beside it (`UpdateEncounterMeleeRim`) instead of
from the stand. The taunt path is unchanged. New stand line `Combat.encounter.stand kind=tank_held_boss` (victim, rooted,
casting, boss_no_go_yd, in_reach), throttled 5 s (BotAI.h `_encounterTankHeldLogMs`). No SQL, no migration.

## Before / after (Blood k/s / Thaedrel 69.4 k/s; Yr band 156.1-195.2 s, Qd8 band 192.0-240.0 s)

| build | copy | enc | kill s | targets | Blood active s | idle gaps >1 s | Blood k/s | ratio | Vampiric Strike casts | Blood Boil k/s | Death Strike casts | barrage on Blood | Blood dmg taken | Guardian dmg taken | deaths |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| before (i1716m7) | p-t | 7 | 145.6 | 13 | 107.4 | 33.9 | 49.1 | 0.71 | 21 | 3.19 | 22 | yes | 2902780 | 2875496 | 0 |
| before (i1716m7) | q-r | 6 | 145.2 | 5 | 107.4 | 32.8 | 53.5 | 0.77 | 14 | 5.84 | 24 | yes | 3797470 | 6035477 | 0 |
| after a21f948165 | p | 1 | 150.9 | 20 | 136.8 | 9.6 | 75.4 | 1.09 | 21 | 8.99 | 33 | no | 4532446 | 6606736 | 0 |
| after a21f948165 | p-w | 4 | 142.9 | 4 | 115.5 | 24.5 | 64.5 | 0.93 | 25 | 3.92 | 31 | yes | 2843176 | 2835676 | 0 |

Reference: active 155.0 s, Vampiric Strike 24 casts / 6.06 k/s, Blood Boil 6.06 k/s, Death Strike 37 casts.
Gaps at the tank stand with the boss out of reach after the fix: 0 s in both pulls; `tank_held_boss` fired at the
Intermission start (victim none) and during Invoke (casting).

Qd8 copies (no Blood; Guardian + Protection tanks): cx enc 2 168.1 s, 18 targets; cx-w enc 5 164.6 s, 16 targets; 25
players, 0 deaths. All four kills: closed-kill-lines.txt, kills.check / kills-check-output.txt (3 PASS). Encounter 3 is
wave A's p raid queuing again into The Twin Fangs (3421): not counted. Every kill is faster than its band, as in
remeasure6.

Files: <wave>-<copy>-ref-players.{txt,json} = `telemetry i1716bl2 encounter N --ref CODE#FIGHT --players --stage <copy>.stage`.

## Open leads

- Anti-Magic Shell 0 casts vs 3: the native Blood rotation has no Anti-Magic Shell rule (only Anti-Magic Zone).
- The Possession Barrage walk-out costs the tank that holds Nek'zali at 28 s about 9 s of activity.
- Blood Boil per cast follows the target count (4-target kill 18.7k vs 20-target kill 34.8k per cast).
- 4pc 1296651 not implemented (not looked at this round).
