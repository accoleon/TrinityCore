# i1777j: raid finder Nek'zali 3470, the script audited against retail mechanic by mechanic

Slice i1777j. Before: bots a9978e750b (i1777i landed); after: f493562af3 (+ c6cca4a02a, the regenerated
`bot_boss_event_cast` SQL, not applied during the after wave: its only semantic change is the new self-cast row for 1307890).
Staging: `docs/reference/wcl/3470-raid-finder-nekzali.stage` as five raids in one stage file (`batch.py`):
`nekzali-batch-b.stage` before (encounters 1-5), `nekzali-batch-c.stage` after (encounters 6-10), the before wave logged
out with `park-b.stage` before the rebuild. Slice bots.conf: Bot.Raid.Enabled = 1, Bot.Stage.SkipFinderItemLevel = 1,
Bot.Debug.CombatMetrics = 1, Bot.Debug.SpellHits = 1. No GM line.

Retail sources: the 8 stored raid finder kills (`i1777h/refs/*.json`), `wcl-ref events` dumps of every Nek'zali ability for
each (`retail-events/`, archive), DB2 (`wowdb2`), BigWigs `Nekzali.lua` and DBM `NekzalitheSoulcoiler.lua`.

## The intermission: is she immune from the Ritual cast or from the tether?

From the tether only. Retail, all 8 kills (`retail-events/ritual-tether-all-refs.txt`): Ritual of Awakening 1295124 begincast,
Soul Transfer summons 12.0-12.1 s later, Ritual of Awakening 1289683 and Tether of Awakening 1289696 applybuff 22.9-23.0 s
after the begincast, one 1289696 stack removed at Echo 1's death, both auras removed at Echo 2's death (the start of
Warcraft Logs' phase 3). 1289696 (DB2 SpellEffect): aura 87 MOD_DAMAGE_PERCENT_TAKEN -99 all schools and aura 40
DAMAGE_IMMUNITY misc 127 (all schools). 1295124 and 1289683 carry no immunity (1289683: dummy, transform 263763, effect 93).
4FPYv9xTKHgcLfrM#2 (`4FPYv9xTKHgcLfrM-2-melee-sunfire-ritual.txt`): melee and Sunfire on Nek'zali run through the Ritual
cast (38.5-40.0 s), melee stops at 54 s (the raid turns to Echo 1, summoned 50.5 s), Sunfire ticks on her until 60 s and stop
at the tether (61.5 s). The Ritual window's damage on her (phase 1 less half her health, `uncoil-*.txt`): 25.5 M (20.4-51.3)
retail; 35.2 M (35.1-36.7) before, 33.9 M (28.7-35.7) after. Tether window: retail 0.0 M; ours 0.00 M (two hits in the
server tick the tether lands, 0.10 M in encounter 9). The i1777h "0.0 M in phase 2" is the reference cut at the tether; ours
was cut at the Ritual cast. No change needed.

## Mechanic table

| mechanic | retail (source row) | ours (script) | verdict |
|---|---|---|---|
| Soulcoil Ignition | 1293664 begincast 0.0, cast 3.0; 1285681 aura 3.0-7.0; Soulcoil Rite 1288772 at 3,4,5,6,7 (T39w) | 3 s precast at the pull, 4 s aura, a Rite per tick incl. the landing | match |
| Soulcoil Rite energy, Uncoiled Rage | not in the logs (energy is not logged; no 1284034 in 8 kills) | +5% per Rite, Uncoiled Rage at 100 | not measurable; never reached in either |
| Essence Rend timing, targets | 1287434 applied 20.0-20.1 s, 4 players; second cast in kills past 55 s | 15 s cast, 5 s link, debuff at 20.0 s on 4 players, 40 s repeat | match |
| Essence Rend damage | removal 0.8-15.0 s after the debuff (8 kills, many 15 s) | every one dispelled, none expired (17 before, 19 after; Server.log `Essence Rend dispelled`) | bot dispel speed, not the script: damage 0.63/0.64 |
| Latent Cultist rise, burst | 1292899 first 26.8-40.1 s, 2-9 hits; 1288554 area hits 11-205 per kill | rise 5.1 s after the Essence Rend removal, burst 1292899, spirit with area 1288554 orbiting | timing match; 1292899 0 hits and 1288554 0.24/0.08: bots stand out of the rise and the orbit (positioning) |
| Possession Barrage | 1284103 begincast 28.0, bolts 34.3 on 25 players | 28 s, 6 s cast, bolts | match (first 0.82, damage 1.08/1.07) |
| Hollowing Strikes | tank melee proc | melee proc 1284110 -> 1284109 | match (0.76/0.92) |
| Restless Amani, Stage One | 1295397 at 40 s, Gravebound Advance 1287533 at 52.6-53.9 (3 pairs) | 40 s, rises 12.7/13.9/15.2 s later | match |
| Restless Amani, Intermission | rises 59.3 s after the Ritual begincast (T39w) | 49.2 s + 10 s = 59.2 s, only while both Echoes live | match |
| Restless Amani, Stage Two | rises 35.2-36.4 s after phase 3 (5 kills) | 22.5 s + 12.7 s = 35.2 s | match |
| Corpse Blight | 1294729 from each dying Amani to the raid, 1307939 stacks on every player | 1294729 at the Amani's death, 1307939 on every player | match in the script; no Amani in our pulls (the Ritual at 34-38 s precedes the 40 s wave, as in the fast retail kills 4FPY and vNkX: 0 units) |
| Ritual of Awakening | 1.5 s cast at 50%; she keeps taking damage | 1.5 s cast at 50%, retreat to the well, damage floored at 10% until the tether | match |
| Soul Transfer summon | 12.0-12.1 s after the begincast, both Echoes at once | 12 s, both | match |
| Tether of Awakening | 22.9-23.0 s after the begincast; immunity aura 40; one stack per Echo; ends at Echo 2's death | 23 s, 1289696 with a stack per Echo, DamageTaken zeroed, ends at Echo 2's death | match |
| Echo 2 wake | Soul Transfer 1.0 s after Echo 1 dies (i1777i) | 1.0 s | match |
| Soul Transfer blast 1295085 | one volley per Echo (2 per kill) | one per Echo | match (the "casts 2.00 high" row counts 1293211 on the reference side) |
| Hungering Pyre, Slithering Flame | 18 s after each Soul Transfer start; split damage | same | timing match; Hungering Pyre damage 1.41/1.41 high (soak count) and Slithering Flame 0.76/0.77 unchanged |
| Uncoiling channel 1290003 | applybuff at phase 3, removebuff 5.0 s later (8 kills); BigWigs starts Stage Two on its UNIT_SPELLCAST_CHANNEL_START and bars Invoke 8 + 5 s later | **before:** the spell's 5 s cast time first, the channel 5-10 s in | **fixed**: a 5 s channel from the stage start |
| Uncoiling raid damage 1292315 | first hit 3.34-3.41 s into phase 3, then one per player per 850 ms (1.11/player-s), 2.0 hits per player in the first 5 s, no extra hit per channel tick | **before:** overflow 1307890 from the stage start (first hit +0.85 s) and each channel tick dealt 1292315 too (1.33/player-s) | **fixed**: overflow from 2.45 s (first hit +3.30 s), the channel ticks deal none; 1.08/player-s, 2.0 in the first 5 s |
| Invoke | begincast 13.0 s after phase 3 (4FPY 119.7 vs 106.7) | 13 s | match |
| Stage Two Barrage, Essence Rend | BigWigs 40 + 5 s, 49.5 + 5 s | 45 s, 54.5 s | match (not reached before our kills) |
| Anguished Echoes | 1294846 hits 7.0-16.6 s in Stage One at fractional times; 9.1-11.2 s into Stage Two; no 1295585/1295586 events in any kill, so the launch source and count are not in the logs | two 4 s missiles (1295585 Attr9 MISSILE_SPEED_IS_DELAY) per Soulcoil Ignition and Uncoiling tick | cannot be matched from the logs: per-hit damage matches (171 k vs 165 k); Stage Two landings moved from +9..+14 s to +4..+9 s with the channel fix (below) |
| Soulcoil Well 1290390 | 2-52 hits per kill, players in the well | areatrigger 41698 at the well | match; our hits are Essence Rend pulls into the well at 16-20 s |
| Soulcoiled | mythic only (BigWigs) | a player who dies in the well is a Rite | no retail row in raid finder |

## Before / after (5 raids each, equal load)

`uncoil-before.txt`, `uncoil-after.txt`, `nekzali-before.txt`, `nekzali-after.txt`, `compare.txt`, `telemetry/encounter-N-ref.*`.

| measure | before (1-5) | after (6-10) | retail (8 kills) |
|---|---|---|---|
| Uncoiling first hit after Stage Two | +0.85 s | +3.30 s | +3.40 s (3.34-3.41) |
| Uncoiling hits per player-second | 1.33 | 1.08 | 1.11 |
| Uncoiling hits per player, first 5 s | 6.0 | 2.0 | 2.0 |
| Uncoiling damage (telemetry --ref) | 1.38 high | 1.16 ok | - |
| Nek'zali, Ritual cast -> tether | 35.2 M (35.1-36.7) | 33.9 M (28.7-35.7) | 25.5 M (20.4-51.3), estimate |
| Nek'zali, tether | 0.00 M | 0.00 M (max 0.10) | 0.0 M |
| Nek'zali, Stage Two k/s | 2147 | 2143 | 1687 (1507-2289) |
| kill time | 142.4 s (139.4-143.1) | 142.1 s (140.2-145.8) | 193.0 s (137.0-204.9) |
| deaths | 0 | 0 | - |

`compare.txt` lists five rows inside 0.75-1.33 before and outside after. Uncoiling is the fixed mechanic. The other four run
on code this change does not touch (Stage One and the Intermission): Soulcoil Well damage 1.04 -> 4.11 (one pull with 2 hits
before, two pulls with 8-9 hits after, all at 16-20 s: players an Essence Rend link pulls into the well); Soul Transfer
damage 1.21 -> 1.40 (per pull 0.21-1.70 before, 0.50-1.83 after); the Soul Transfer / Hungering Pyre interval 0.76 -> 0.72
(per pull 0.73-0.76 before, 0.70-0.78 after: Echo 1's lifetime, the raid's damage).

Anguished Echoes after the channel fix: its launches follow the channel's ticks, so Stage Two's landings moved from
+9.0..+14.0 s to +4.0..+9.0 s after the stage start; retail's Stage Two hits are at +9.1..+11.2 s. The ratio was already
outside before (damage 2.09 high, 3.16 after). Retail logs no launch event, so the trigger cannot be read from them.

## Follow-up: Anguished Echoes on the reference kills' windows (commit 217179eb7d, wave 3 = encounters 11-15)

Retail (`anguished.txt`, the 1294846 damage rows of the 8 kills; no 1295585/1295586 event is logged): Stage One hits at
7.0-16.6 s from the pull (median 12.3), 3.5 (2-15) hits per kill; Stage Two hits 9.1-11.2 s after its start (median 9.8),
2.0 (0-8) per kill; 154 k per hit. With the 4 s flight (1295585 Attr9 MISSILE_SPEED_IS_DELAY) the launches run 3.0-12.6 s
(from the Ignition aura, 9.6 s, past its 4 s) and 5.1-7.2 s into Stage Two (after the 5 s Uncoiling channel). Neither is the
1-s tick grid (fractional hit times), so the script now launches single missiles at random moments of those windows: ten
from the Ignition aura over 9.6 s, six over 5.1-7.2 s of Stage Two; the channel's ticks launch none.

| measure | before (1-5) | after (6-10, channel fix) | wave 3 (11-15) | retail |
|---|---|---|---|---|
| Stage One hit times | 9.0 (7.0-11.0) | 10.0 (7.0-11.0) | 13.7 (7.3-16.6) | 12.3 (7.0-16.6) |
| Stage One hits per kill | 3.0 (0-4) | 6.0 (1-22) | 4.0 (0-22) | 3.5 (2-15) |
| Stage Two hit offsets | 11.0 (9.0-14.0) | 7.1 (5.0-9.0) | 10.6 (9.2-11.1) | 9.8 (9.1-11.2) |
| Stage Two hits per kill | 6.0 (0-26) | 10.0 (0-17) | 3.0 (2-10) | 2.0 (0-8) |
| damage per hit | 170 k | 163 k | 163 k | 154 k |
| Anguished Echoes damage (telemetry --ref) | 2.09 high | 3.16 high | 1.45 high | - |
| Uncoiling first hit / rate | +0.85 s, 1.33 | +3.30 s, 1.08 | +3.30 s, 1.07 | +3.40 s, 1.11 |
| Uncoiling damage | 1.38 high | 1.16 ok | 1.13 ok | - |
| kill / deaths | 142.4 s / 0 | 142.1 s / 0 | 143.8 s / 0 | 193.0 s |

The rows read as variation (`compare-after2.txt`, before 1-5 against wave 3; per pull, the three waves pooled):
- Soul Transfer 1295085 damage: before 1.70 0.99 1.21 1.39 0.21; after 1.82 0.98 1.83 0.50 1.40; wave 3 0.56 1.51 2.59 1.55
  0.77; pooled 1.39 (0.21-2.59); Mann-Whitney before vs wave 3 p = 0.60, before vs after p = 0.46.
- Soul Transfer / Hungering Pyre interval: before 0.76 0.76 0.76 0.73 0.73; after 0.72 0.70 0.71 0.78 0.74; wave 3 0.72 0.74
  0.72 0.80 0.75; pooled 0.74 (0.70-0.80); p = 0.46 and 0.25.
- Soulcoil Well 1290390 hits per pull, all at 15-20 s (Essence Rend pulls into the well): before 0 2 0 0 0, after 9 0 8 0 0,
  wave 3 0 0 4 0 0; the ratio exists only for the pulls with hits (1.04 one pull, 4.11 two, 2.14 one).
- Hollowing Strikes: 0.76 before, 0.92 after, 0.91 wave 3 (inside).
