# i1903bp: route pull 10 gather by pack, at +24 (item 1903)

Base: slice/i1903bm 810c27fcb76 (dodge while channelling, tank pack facing out of melee reach), linear.
Staging: `den-key24.stage` / `den-key2.stage` (copies of `../i1903bm/`), concurrent copies per wave
(`./stack.sh stage i1903bp <file> --suffix X`), no GM command after the stage. Each wave uses fresh bot names: a re-staged
(reused) bot keeps its auras across the restart (Sated from the earlier wave's Bloodlust), and wave 2's reused +24 parties
wiped at route pull 7 (6 of 10, lust on Sated bots) - wave 2 is read for the gather only.

Readers:
- `ref_gather.py [A B]` - the reference Rq8vjW6TXLaMwYPA#1 tank (actor 1): every cast with its own game position, its buffs,
  each enemy's first event in the window with its position, the melee swings on it, and every party cast.
  Output `ref-gather.txt` (100-126 s), `ref-gather-108-132.txt` (108-132 s, with the party casts).
- `gather_table.py DB RUN SUFFIX...` - per party: chain 21 begin, first draw, gather length (chain begin -> collapse_begin),
  packs (legs), defers/skips, secure-hold seconds, melee swings on the tank in the gather (landed, from behind), its movement
  abilities, the stand's start (creatures fighting, tank health), the tank after the stand, party deaths, The Hoardmonger.
- `gather_timeline.py DB RUN SUFFIX` - the tank's chain 21 rows (`wave*-timeline-*.txt`).
- `../i1903bm/gather_damage.py` - health removed from the tank in the gather by source (`wave*-gather-damage.txt`).

| wave | run_id | build | +24 parties | +2 party |
|---|---|---|---|---|
| 1 | 3 | 970985ecf18 (pack legs, defer, no secure on the puller's attackers, gather movement abilities) | a-j (cut by the wave 2 build) | k |
| 2 | 5 | d347de624fe (+ a leg arrives within the creature's aggro radius; draw waits out the global cooldown) | a-j (reused bots) | k |
| 3 | 7 | 46dc35db980 (+ Ring of Peace on the gather walk; Surging Totem waits for the stand; `pull_gather` party-wide) | l-u | v |
| 4 | 9 | 67518d07eaf (+ deferral only while an undeferred pack is left) | w x y | z |
| before | i1903bm run 4 | 0b3d7797607 | `before-i1903bm-w2-gather.txt` | |

## The reference's gather (`ref-gather.txt`)

Route pull 9 (Keen-Eyed Strikers, Matriarchs at (4288, -5105)) ends about 107 s; the tank's last swing taken is 107.06 s.
The tank then walks west with its movement abilities, tags each pack from range or by passing it, and stands at the last
pack:

| s | tank at | what |
|---|---|---|
| 110.71 | (4247.9, -5098.7) | Roll |
| 111.75 | (4223.8, -5093.4) | Expel Harm (24 yd in 1 s: the Roll) |
| 112.60 | (4207.9, -5089.4) | Tiger's Lust (116841, +speed, buff 112.60-118.61) |
| 114.02 | (4192.1, -5085.2) | Keg Smash on Territorial Matriarch #5 of route pull 10 (spawns at (4189-4200, -5058..-5068), 22 yd); Fiery Shrapnel hits all five at 114.78 |
| 116.45 | (4171.5, -5086.8) | Ring of Peace (116844) at its feet: route pull 10's pack is knocked back and reaches the stand at 125.6 s |
| 117.62 | (4161.9, -5093.7) | Provoke on Thornclaw Gatherer #8, 25-27 yd (route pull 12's at (4140-4146, -5072..-5080)); the rest of route pull 12 does not come (Gatherer #9 joins at 132.9 s) |
| 118.08 | (4158.4, -5097.5) | Roll |
| 119.85 | (4153.3, -5128.2) | Keg Smash on Territorial Matriarch #8: the Curious Yearling formation (route pull 11, (4160-4167, -5153..-5158)) joins at 120.70 |
| 120.77 | (4149.4, -5126.7) | Roll |
| 122.22 | (4129.5, -5124.2) | Blackout Kick on the Spirit of Hunger pack (route pull 11, (4120-4126, -5121..-5127)): the stand |
| 122.83 | | Spear Hand Strike on Earthwhisper Tender #1's Earth Bolt (cast 122.0 s) |

The gather is 8.2 s from the first tag to the stand, four packs, one ranged tag each (Keg Smash twice, Provoke once, one
melee hit at the stand), three Rolls, Tiger's Lust and Ring of Peace; no melee swing on the tank from 107.06 s to 122.49 s.
The patrolling Spirit of Hunger 11000565 (path (4167, -5071) <-> (4194, -5151), waits 5.3 s at each end) is not pulled.

The healer (`ref-gather-108-132.txt`): Ghost Wolf 114.64, Spirit Walk 117.76 on the walk; at the stand Totemic
Projection + Surging Totem 122.47-122.69 s, Riptide on the tank 124.13, Chain Heal 126.27, Healing Wave 128.59, Wind Shear
130.41. No Spirit Link Totem, Healing Stream or Earth Shield cast in 108-132 s.

## Changes

1. **Pack legs** (`BotPullApproach::GatherPacks`, `BotPullApproachOrders::MakePlan`): the chain's creatures are joined into
   packs - creatures within the assistance radius of each other (`CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS`, the radius a
   drawn creature's `CallAssistance` reaches), transitively, or a formation whose members assist each other
   (`creature_formations` groupAI 3) - and the gather has one leg per pack, its nearest creature the target. A chain on a run
   with a route is drawn nearest pack first over all its route pulls (route 10, route 12, the Spirit of Hunger pack, the
   Yearlings); a carry gather keeps its route pull order. A pack leg ends when any of its creatures fights the party; the
   members not fighting yet get a leg each at the gather's end (they have joined by then and end at once).
   Chain 21: 17 legs -> 4 (5 when the patrolling Gatherer 11000603 stands more than 10 yd from its pack).
2. **No hold while dragging** (`Advance`): a leg with no way round while the drawn creatures fight goes to the gather's end
   once while another undeferred pack is left (it held 2.5 s per creature before); with only deferred legs left the puller
   holds as before. A gather leg's join bound runs from the puller's arrival within its creature's aggro radius (it ran from
   the leg's start, so a far pack was skipped `no_join` after 10 s of walking).
3. **Secure hold only for a creature on another member** (`LeastHeld`): a drawn creature that attacks the puller follows
   it; the puller stops only for one attacking another member.
4. **Movement abilities on the gather walk** (`BotAI::UseGatherWalkAbility`, why `gather`): the tank's waypoint walk and leg
   walk spend the speed and dash rows (Tiger's Lust 116841 added to the table, Roll, Chi Torpedo) - a tank used only
   charge/leap rows on a walk to its victim. Every wave-3 tank casts Tiger's Lust and 3-4 Rolls in its gather.
5. **Ring of Peace on the gather walk** (`GatherRing`): when a creature attacking the tank stands within 6 yd and the walk
   ahead is 15 yd or more, the tank drops Ring of Peace 116844 at its feet (area trigger 718 knocks entering enemies out).
   One ring per gather in every wave-3 party (`pull.chain` result `ring`).
6. **Stand heals**: `pull_gather` is read by every member of the run (it was the tank's only); the Restoration Shaman's
   party Surging Totem rows wait while the tank draws (`pull_gather != 1`). i1903bm's healers cast Surging Totem 15.5-16.4 s
   into the gather (at the first draw) and Spirit Link in c and h mid-gather; the reference places the totem at the stand.
   The Brewmaster's `pull_gather` rows (Fortifying Brew at the stand, Purifying Brew banking, Invoke Niuzao) are unchanged.
7. `draw_failed` rows: the taunt draw waits out the global cooldown and a refused draw retries after a second (k wave 1
   wrote 30 rows in 0.2 s); the row carries `cast_result`.

## Check

`gather_table.py` per wave (`before-i1903bm-w2-gather.txt`, `wave2-gather.txt`, `wave3-gather.txt`, `wave4-gather.txt`).
Gather = chain 21 begin to `collapse_begin` (our tank starts 80-120 yd east, at route pull 9's end; the reference's 8.2 s is
first tag to stand).

| | first draw after chain begin | gather | packs | swings in the gather (landed, from behind) | tank hp at stand start | tank after the stand start |
|---|---|---|---|---|---|---|
| reference | (route 9 end ~107 s -> tag 114.0 s: 7 s) | 114.0 -> 122.5 s (8.2 s from the tag) | 4 | 0 (107.06-122.49 s) | 48% (123 s) | survives (24% at 127 s, 95% at 129 s) |
| before (i1903bm w2, 6 at the stand) | 13.2-14.0 s | 34.3-51.1 s | 17 legs | 15-63 (6-25, 0-10); pooled 173 (75, 32) | 51-100% | dies 2.4-12.9 s (g survives, 3 creatures) |
| wave 2 (8 at the stand, reused bots) | 4.7-5.7 s (i 28.9) | 17.1-39.2 s | 4-5 | 4-19 (3-15, 0-11) | 9-99% | dies 0.8-21.8 s; f survives (14 creatures, 48%) |
| wave 3 (6 at the stand) | 4.7-5.8 s (q 12.6) | 16.2-28.2 s | 4-5 | 5-24 (2-10, 1-6); pooled 68 (35, 20) | 14-83% | dies 3.1-35.8 s |
| wave 4 (3 at the stand) | 4.7-5.8 s | 18.2-27.6 s | 5 | 6-17 (2-7, 1-3); pooled 36 (15, 6) | 48-70% | dies 0.6-3.1 s |
| pooled waves 3-4 (9) vs before (6): median / worst | 5.2 / 5.8 s vs 13.6 / 13.8 s | 20.1 / 28.2 s vs 37.4 / 51.1 s | | 9 / 24 vs 21.5 / 63; pooled 104 (50 landed, 26 behind) vs 173 (75, 32) | 51% / 14% vs 81% / 51% | 3.4 / 0.6 s vs 10.9 / 2.4 s (g survives) |

Wave 3 per party (`wave3-gather.txt`): l 18.5 s, 9 (6, 4), stand 9 creatures at 76%, dies 35.8 s; m 28.2 s, 14 (9, 6), 16 at
44%, dies 3.9 s; n 16.2 s, 8 (2, 1), 9 at 75% (the Spirit pack and Yearlings skipped after both legs deferred), dies 23.7 s;
o 24.0 s, 8 (5, 3), 17 at 83%, dies 3.4 s; r 17.6 s, 5 (3, 2), 13 at 27%, dies 6.9 s; s 20.1 s, 24 (10, 4), 14 at 14%,
dies 3.1 s; q died in the regroup's secure hold (a Matriarch on a member, 4 s bound) before its stand; p, t, u wiped before
route pull 10 (route pulls 5-7).

Health removed from the tank in the gather (`wave3-gather-damage.txt`): 1.1-2.9M, of it Earth Bolt 1241214 0.3-1.0M
(1-3 bolts of 235-404k landed per party; 1-3 kicked) and Stagger 0.1-0.5M; melee 0.1-1.1M. The tank keeps walking now, so
the drawn Earthwhisper Tenders cast Earth Bolt at it instead of reaching melee (before, the secure holds let them close);
the Ring of Peace knock-back keeps them at range too. The reference kicks the one Earth Bolt cast at the stand (Spear Hand
Strike 122.83 s) and takes none in the gather.

Wave 4 (`wave4-gather.txt`): w 18.2 s, 13 (6, 2), 12 at 51%, dies 0.6 s; x 27.6 s, 17 (7, 3), 17 at 48%, dies 2.1 s; y
21.8 s, 6 (2, 1), 11 at 70% (a Spirit of Hunger's 1238725 0.8M in the gather), dies 3.1 s. +2 z: 17 creatures at 100%, the
deferred Spirit of Hunger pack drawn last at 18.6 s after the patrol walked on (no skip, against wave 3 v and n).

The gather is faster and takes fewer swings, but the stand is worse than before: the tank enters it lower (median 51% vs 81%)
and dies sooner (median 3.4 s vs 10.9 s). Before, the long gather's secure holds and regroup let Earth Bolt casters reach
melee and the tank heal between legs; now the pack reaches the stand together, the tank carries the gather's Earth Bolt
and Stagger in, and 11-17 creatures close on it at once (the reference's arrive over 3 s: the Spirit of Hunger pack at
122.5 s, Gatherer #8 123.6 s, route pull 10's pack 125.6 s after its Ring of Peace).

Route pull 10 survival: no +24 tank of waves 3-4 survives its stand (wave 2 f does). The Hoardmonger: no +24 party reaches it
(reference 270 s). +2 regression: v (wave 3) The Hoardmonger pulled 574 s, kill 32.7 s, 0 deaths; k (wave 2) 558 s,
35.0 s, 0 deaths (i1903bm k 493 s / 32.2 s; i1903bi +2 copies 537-586 s). v's chain 21 ends 20 s earlier than i1903bm k's
(181 vs 201 s), its skipped packs are pulled after it (201, 233 s); the rest of the gap is in the walk after chain 11
(266 -> 574 s vs 265 -> 493 s), which no change here touches.

## Open

- The +24 stand kills the tank sooner than before (0.6-36 s, median 3.4 s): 9-17 creatures arrive together at the regroup
  point and the tank enters at a median 51%; the reference's arrive over 3 s (its Ring of Peace delays route pull 10's pack
  by 3 s) and it stands at the last pack (no regroup walk back to the members); the stand sustain gap
  is `../i1903bi/README.md`'s (b wave 2: 2.7-3.2M/s before Stagger with 5-6 swings a second, healing received 33-166 k/s
  against the reference's 442 k/s).
- Earth Bolt in the gather (0.3-1.0M per party): the drawn Tenders cast while the tank runs; nobody is placed to kick them.
- Swings in the gather: 50 landed of 104 in waves 3-4, 26 from behind; the reference takes none. The chasing pack catches the
  tank between Rolls (Roll charges are spent on the first walk to route pull 10, out of combat).
- The Spirit of Hunger patrol 11000565 blocks the way to route pulls 11 and 12 in 6 of 10 gathers (`defer` rows); the
  reference passes it.
