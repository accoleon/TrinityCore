# i1903bh: The Hoardmonger's abilities and the Den trash before it against the retail fights (item 1903)

Base: bots 3872576aea4. Boss-script hunk of slice/i1903bf 80282ca1888 (Spoiled Supplies: two throws on odd ticks, one on even)
cherry-picked as 3eb71dfe8ed. Staging: `../i1903ai/den-key2.stage` (+2, copies a, b) and `den-key5.stage` (the i1903bf +5 file:
den-key2 with `keystone 586 5`; copies c, d), four concurrent parties, organic keystone runs from the first pull through The
Hoardmonger on build b6da641e345. Raw windows: `RAW-WINDOWS.md`.

Readers: `ref_trash.py` (retail, per creature and ability up to the end of The Hoardmonger's pull: casts, creature-minutes,
landed hits, damage per hit, also over the non-tank players), `slice_trash.py` (ours from the telemetry database beside it),
`ref_mushrooms.py` (Spoiled Supplies casts, Toxic Spores applications, Putrid Burst hits per pooled fight), `ref_slams.py`
(slam casts and hits per pooled fight), `ref_intervals.py` (per creature, the interval between cast starts and the share of
begun casts that went off). Retail fights: +2 24748409, +3 27453127, +4 25942770, +5 27421393 (`ref-trash-2-5.txt`,
`ref-intervals-2-5.txt`); `ref-mushrooms.txt` and `ref-slams.txt` pool every stored run (19 Hoardmonger kills, +2..+25).

## 1. Causes

- **Ravenous Bellow 0.72**: the tooltip of Ravenous Bellow 1234681 and Hearty Bellow 1235125 says "Ignores armor"; no client
  attribute carries it, and the core reduced both (SchoolMask 1, physical) by the victim's armor (`Unit::IsDamageReducedByArmor`).
  Per landed non-tank hit before the fix (i1903bf telemetry): +2 0.73, +5 0.77, the direct hit and the ticks alike (retail +2
  direct 128.5k / tick 23.3k, ours 91-108k / 16-17k), while Spoiled Supplies (nature) was 0.95-1.00 per hit. Fix:
  `spell_custom_attr` SPELL_ATTR0_CU_IGNORE_ARMOR on both.
- **Putrid Burst 1-12M**: the burst of a Rotten Mushroom nobody touched in its 12 s (spell 1245593 text). Retail: 0 Putrid Burst
  hits in 19 pooled Hoardmonger kills; every mushroom is touched (`ref-mushrooms.txt`: Toxic Spores applications 6 a Spoiled
  Supplies channel, 12 once the Mushroom Pile empowered the boss: +24 42 = 3x6 + 2x12). Ours: no soak rule for the mushrooms,
  so the bots touched one by chance and the rest burst; and the script threw a mushroom on even ticks only (3 a channel, 6
  with Overflowing Supplies). Fix: a mushroom every tick (6), two per tick with Overflowing Supplies (12); encounter 3207 gets an
  `areatrigger` soak rule (one member per mushroom, fewest Toxic Spores stacks first) and the mushroom's touch / burst close the
  soak lane's circle (`BotSoakOrders::NoteCastLanded`).
- **Bonespike Slam 0 hits at +2 vs retail 1**: not a defect. Pooled retail: 70 slam casts, 2 hits (both on the tank) =
  0.03 hits per cast (`ref-slams.txt`); the +2 reference holds one of the two. Ours 0 hits in 4 casts this run, 1 in 6 in
  i1903bf. Cast timing in band (below).
- **Trash cadence**: the SmartAI repeat timers match retail's cast-start intervals (`ref-intervals-2-5.txt`: Earth Bolt 6.0 s,
  Insatiable Hunger 6.0 s, Feast of Misery / Starvation Effigy 25.5 s; ours 2.5-9 s, 6-6.5 s, 25.5-27.5 / 23.5-26.5 s). The
  per-minute counts of casts that went off differ by interrupts: retail kicks most Earth Bolts (79 begun, 27 went off),
  Healing Breeze (25 / 4) and Insatiable Hunger (33 / 16). No trash script change.
- **+5 per-hit ratios are raised by the affix**: our +5 runs have Xal'atath's Bargain: Ascendant (148); the bots let the
  Orbs of Ascendance land, so creatures carry Xal'atath's Gift 1221063 (+5% damage per stack): The Hoardmonger x9 in instance
  3, Earthwhisper Tenders x10 (`Cosmic Ascension` lines in Server.log). The retail +5 ran Pulsar. +2 (no affix) is the clean
  per-hit comparison.

## 2. Check: The Hoardmonger (encounter reports `encounter-1..4.txt|json`, `check-result.txt` 8/8)

Ratios ours/retail; damage = amount + absorbed (stagger included, as i1903bc/bf); retail rows `../i1903bc/ref-ability-damage-2-5.txt`.

| ability | +2 enc 1 (inst 1) | +2 enc 3 (inst 2) | retail +2 | +5 enc 2 (inst 4) | +5 enc 4 (inst 3, Gift x9) | retail +5 |
|---|---|---|---|---|---|---|
| kill s | 35.3 (0.83) | 34.2 (0.80) | 42.5 | 61.5 (0.78) | 60.6 (0.76) | 79.3 |
| deaths | 0 | 0 | 0 | 0 | 0 | 0 |
| Ravenous Bellow | 1,896,867 / 55 (1.05) | 1,837,576 / 55 (1.02) | 1,809,655 / 55 | 2,689,545 / 55 (1.20) | 2,295,260 / 55 (1.02) | 2,247,790 / 55 |
| Hearty Bellow | - | - | - | 2,081,068 / 45 (0.91) | 2,096,538 / 45 (0.92) | 2,278,931 / 55 |
| Spoiled Supplies | 667,920 / 8 (0.90) | 508,619 / 6 (0.68) | 743,736 / 9 | 1,235,468 / 9 (0.68) | 1,279,711 / 9 (0.70) | 1,818,202 / 18 (2 casts) |
| Toxic Spores | 167,131 / 9 (1.67) | 150,975 / 8 (1.50) | 100,351 / 6 | 386,117 / 16 (0.46) | 1,579,484 / 26 (1.88) | 841,164 / 37 |
| Putrid Burst | 0 | 0 | 0 | 0 | 0 | 0 (i1903bf: 1.0-6.2M) |
| Bonespike Slam | 0 hits | 0 hits | 1 hit 263,694 | 0 | 0 | 0 |
| Bonespiked | 0 | 79,901 / 6 | 34,755 / 3 | 185,934 / 9 | 36,420 / 2 | 55,532 / 3 |

Per landed non-tank hit (`trash-key2.txt`, `trash-key5.txt`): Ravenous Bellow +2 1.05 (was 0.73), +5 1.16; Hearty Bellow +5
1.17; Spoiled Supplies +2 1.00, +5 1.40 (Gift); Toxic Spores +2 1.12.

Mushrooms: 35 touched, 0 burst (33 `controller soak` rows planned 1 / ordered 1 / landed 1); i1903bf: Putrid Burst 5-35 hits a pull.

Timing (`hoardmonger-timeline.txt`, s from the pull; retail from `../i1903bc/ref-ability-damage-2-5.txt` and `ref-mushrooms.txt`):
Ravenous Bellow cast start 6.7 (retail +3/+4/+5 cast ends 9.7/10.0/8.9 = starts 6.7/7.0/5.9 for the 3 s cast); slam leap
19.7-20.8 and cast 20.6-21.7 (retail slam cast ends 21.1-23.7 at +2..+5, 4 s cast); Spoiled Supplies 28.8 (retail first cast
29.6-35.8, median 31.4 over 19 kills: 0.92); Hearty Bellow 49.5 (retail +4/+5 53.7/53.9); piles 90 % at 4.0-4.6 s, 70 % at
9.7-13.0 s, 40 % at 18.8-43.5 s.

## 3. Trash before The Hoardmonger (`trash-key2.txt`, `trash-key5.txt`)

Ours two instances per key from the first pull, retail one run per key; casts per minute alive (retail pooled over +2..+5),
damage per landed non-tank hit at the same key. Out of band (outside 0.75-1.33) at +2:

| creature | ability | ours cpm / retail | ratio | per hit ratio | read |
|---|---|---|---|---|---|
| Earthwhisper Tender 241814 | Earth Bolt 1241214 | 4.86 / 3.31 | 1.47 | 0.91 | cast starts every 6.0 s on both; retail kicks 52 of 79 |
| Earthwhisper Tender 241814 | Healing Breeze 1297696 | 0.81 / 0.49 | 1.65 | - | retail 25 begun, 4 went off (kicked) |
| Starvation Effigy 245567 | Insatiable Hunger 1238801 | 8.52 / 6.11 | 1.39 | - | 6.0 s channel back to back on both; retail 33 begun, 16 went off |
| Spirit of Hunger 245855 | Starvation Effigy 1238760 | 4.43 / 2.75 | 1.61 | - | interval 25.5 s on both; ours lives longer per minute of damage (creature-minutes 2.71 vs 1.88) |
| Curious Yearling 241809 | Mother's Wrath 1238053 | not recorded | - | - | instant, no cast bar: our telemetry records only cast-bar casts |
| Keen-Eyed Striker 241816 | Razor Dive 1238440 | not recorded | - | 0.99 (1238439) | as above |
| Thornclaw Gatherer 241813 | Rotten Ground 1297701 | instant | - | 0.84 | 4 hits a run vs 1 (+2) / 28 (+5): the bots step out (i1903h) |

Every other ability is in band per hit at +2 (Feast of Misery 1.04, Rotten Supplies 0.93, Razor Dive 0.99, Earth Bolt 0.91).
At +5 the per-hit ratios carry the Ascendant Gift stacks (Feast of Misery 1.43, Spoiled Supplies 1.40).

## 4. Still open

- **Orbs of Ascendance**: the bots never disrupt an orb, so every +5 creature stacks Xal'atath's Gift (up to x10). No roadmap item
  owns orb handling (item 1411 implemented the affix).
- **Kill time** 0.76-0.83 of retail (party damage; other items).
- **Interrupt share** (bots let more Earth Bolts, Healing Breezes and Insatiable Hungers go off than retail): the bots' kick lane,
  framework; our telemetry has no record of begun creature casts, so the begun/went-off share is read on retail only.
- **Toxic Spores** spread: retail +5 37 hits at 22.7k; ours 16-26 hits, 24k-61k per hit (stacks on 3-4 members at +5).
- Spoiled Supplies first cast 28.8 s vs the pooled 31.4 s median (0.92, in band); not changed.
- Guide: the root guide patch `root-guide-hoardmonger-soak.patch` (the encounter 3207 block) must land with the compiled SQL
  `sql/updates/characters/master/2026_12_20_04_characters_bot_encounter_guides_hoardmonger_mushroom_soak.sql`.
