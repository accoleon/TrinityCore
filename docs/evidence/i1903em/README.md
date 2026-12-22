# i1903em: Starvation Effigies, why they live and what was changed (item 1903)

Offline run on bots 75e66390504 + 61c2482844c (`slice/i1903ea`, second merge round). No party was staged: the effect in play is **not measured**. Ours: 996
Effigies 245567 in the +24 parties of i1903dd, df, dg and dn. Reference: 26582959 (+24) and the seven other stored runs from +18 to +25; creature timers and places from all 24 stored runs.

## 1. The reference (`ref-effigy.txt`, `ref-despawn.txt`, `ref-stop.txt`)

| | reference +18..+25 (29 Effigies) | +24 run (5) | ours (996) |
|---|---|---|---|
| health at +24 | 3,531,514 | same | 3,533,209 |
| distance from its Spirit 245855 at the summon, median | **11.6 yd** (73 Effigies, 24 runs) | | **0.7 yd** (979) |
| distance from the tank at the summon / at its death, median | 12.1 / 4.6 yd | 12.6 / 3.2 yd | 3.7 yd / - |
| summon to its first cast bar | **2.0 s** (69 of 86 in 1.95-2.15 s) | | **0.0 s** |
| one cast to the next | 6.0-6.2 s (54 of 65) | | 6.0-6.5 s |
| the Spirit's summons | every 24.2-27.2 s | | not compared here |
| first damage after the summon, median | 0.7 s | 1.2 s | - |
| life of the killed ones, median | 9.8 s (25 of 29 killed) | 9.6 s | 6.7 s, p75 10.1, **p90 30.0** (914 killed) |
| finished casts per Effigy | 0.59 | 0.6 | **2.5** |

- It dies to the whole party's cleave and single-target damage together; no spell stands out (no one ability is above 25% of a killed Effigy).
- **No cast was ever stopped**: of 151 casts begun 68 finished, 74 ended with its death, 9 with its leaving. The spell has no prevention type, so no kick
  order can help. Killing it is the only answer; nothing is needed from i1903eh.
- Stacks members carry at a Feast in the +24 run: 3 of 16 member-casts with one, none with two (i1903ef `ref-state.txt`).
- Leaving with the Spirit is **open**. In 11 logged cases an Effigy vanished within 1.1 s of a Spirit's death; in 6 others one lived on 7.7 to 33 s after its own Spirit's death and was
  killed (`ref-leave.txt`, `ref-outlive.txt`). Its SummonProperties 4873 carry `DontDespawnOnSummonerDeath`. Not changed: only 35 of our 1293 finished casts with 2 or more members alive came after a Spirit's death.
- Not found in the logs: any grip or stun on one. The immunity row -172 stands.

## 2. Ours: where the time goes (`cause1.txt`, `feast1.txt`, `standat1.txt`, `away1.txt`)

The usual Effigy dies faster than the reference's. **The stacks come from the tail**: the 114 Effigies with 6 or more finished casts make 1665 of the 2488. Most of those casts (1195) found one or no
living member. Of the casts in the 25 s before the 133 Feasts with 2 or more of them:

| casts | cause |
|---|---|
| 187 | no member within 10 yd, no order on it, more than 8 yd from the tank; age 30 s, nearest member 19 yd (medians) |
| 64 + 38 | a member within 10 yd, no order on it, more than 8 yd from the tank (members dead / all alive) |
| 88 + 42 | ordered and near (members dead / all alive); age 6 s: the first cast, begun 2 s too early |
| 32 | near, not ordered, by the tank |
| 57 | party dead, no dealer alive, or ordered but away |

- **Not ordered because of a rank.** Beyond 8 yd of the tank it ranked after its Spirit: the dealers' orders in those seconds were on Spirits (1451 s) and Earthwhisper Tenders (1322 s).
- **The tank gave it up.** The stand lane walks the pack onto it; one refused step ended that for good: `stack_blocked` 120 of 144. That row carried no reason; the lane's other steps were refused mostly for ground areas (`away1.txt`), so the same is inferred here. Where the tank stayed away at
  a stand, 27 of 36 Effigies had that row. In 40 of 76 such cases the last stand was over 60 s old, where the lane did not run at all.
- **Range refusals** (1070): the bot stood 122 yd away (median, 93 with a known place), sent after a death or while travelling; the planner did not ask whether the member reaches the target.
- Damage on an ordered Effigy with everyone alive is 551k a second (median): no shortage.

## 3. Changes

1. **Core, `SpellEffectInfo::CalcRadius`**: a random destination uses the ring from RadiusMin to RadiusMax. The minimum was subtracted and never added back. 1012 effects in the client data have such a ring; of the 110 spells the Den of Nalorakk
   uses only 1238760 does (`radius-reach.txt`). **Effects outside this dungeon were not checked one by one.**
2. **SQL `2026_12_21_12_world_...effigy_timers`**: first cast bar 2.0-2.1 s after the summon, repeat 6.0-6.2 s.
3. **Tank lane** (`BotPullApproachOrders::Stand`): the spot beside an immobile kill-first creature is chosen among 64 on rings of 2.5 to 7 yd and picked again when ground covers it; a step turns up to 67.5 degrees; with none
   safe the tank crosses the ground above 60% health (in a stand's first 60 s only); a blocked walk is tried again after 1 s, a timed-out one after 4 s. The walk also runs in trash fights outside that window (`AnchorFight`: no boss, no
   pull walk, no creature loose on a member beyond 10 yd). `stack_blocked` rows now carry the refusal counts.
4. **Target lane** (`BotTargetPlan::WorthWalk`): a dealer goes to a creature away from the stack when the health its casts take is more than the walk costs. Read from the creature's own script: the share a cast takes, its period, the time to the next
   finish. Measured: a fight a second longer costs a member 0.3% of its health per enemy fought (`loss.txt`), the focus target takes 1.4 enemies' worth of the damage (1.4 / n, `share.txt`). While the tank brings the stack, only the time until
   it arrives counts as lost. Only casts that lower maximum health are read; other kill-first creatures keep their rank.
5. **Target lane**: no order on a target the member does not reach; on trash it gets the next one by rank.

No creature id in the code, no guide change, no new `Bot.*` key.

## 4. Replay (`replay1.txt`)

904 Effigies, 818 Feasts on 3 or more members; share of Feasts by finished casts in the 25 s before.

| | life median / p75 / p90, s | finished casts each | 0 | 1 | 2 | 3+ |
|---|---|---|---|---|---|---|
| logged | 6.7 / 9.9 / 46.8 | 1.34 | 57% | 27% | 6% | 11% |
| old rules in the model (its error) | 7.6 / 11.2 / alive | 1.53 | 50% | 31% | 7% | 12% |
| + cast timer | 7.6 / 11.1 / alive | 1.12 | 68% | 17% | 4% | 11% |
| + summon ring, **old bot rules** | 48.5 / 87.1 / alive | 5.64 | 36% | 7% | 2% | **55%** |
| + new tank and target rules | 9.1 / 12.1 / 32.3 | 1.03 | 54% | 34% | 6% | 6% |

- **The four parts belong together.** The summon ring alone, as retail has it, puts every Effigy outside the 8 yd where the old rules look. That row is a worst case: it holds the tank in place when its walk is blocked.
- Feasts with 2 or more recent casts: 17% logged, 12% replayed. Feasts with one or more stay about where they were (43% logged, 46%): the retail Effigy is farther away, which gives back most of what the later first cast wins. The reference has 0.59 casts per Effigy.
- **The share of the new walks that stay blocked is an assumption** (15% above). From 0 to 83% the 2+ share stays at 11 to 12%, because dealers then walk themselves.

A replay cannot show: whether the tank's steps are accepted among real ground areas, whether the pack follows, what the walks cost the party's damage (i1903cy sent single dealers 30 to 60 yd out of a 17-creature stand and lost by it; this rule's farthest walk, with the stack not coming, is about 58 yd at 6 enemies, 42 at 9 and 22 at 17), deaths avoided and what follows from
them, and the summon ring near walls or beside packs not yet pulled.

## 5. Offline checks

Clean build and boot at 7feaf815864; SQL check `verdict: ok`; no DBErrors.log line and no failed `Validate()` (53 before and after) that the boot of the merge alone lacks; 371 offline cases pass (`unit-tests.txt`), five new:
three for the target planner, two for the stack geometry. `bot-state-teardown.py` fails with 14 findings, none in a file changed here.

## 6. One later combined party run can check

`python3 readers/check.py <bots-events.sqlite>` prints all of these; `check-before.txt` holds the four archives.

| number | before (dd / df / dg / dn) | expected |
|---|---|---|
| distance from the Spirit at the summon | 0.7 yd | 11 to 12 |
| summon to the first cast bar | 0.0 s | 2.0 to 2.1 |
| life, median / p90 | 6.4-7.4 / 23-34 s | 8 to 10 / below 33 |
| finished casts per Effigy | 2.3 / 1.9 / 3.1 / 2.2 | about 1 |
| Feasts with 2+ finished casts in the 25 s before | 14 / 14 / 23 / 7% | about 12% |
| orders on Effigies refused for range | 1070 in all | near 0 |
| `stack_blocked` per `stack_immobile` | 0.83 | the count can rise (retries); read `spot_safe` and the refusal counts |

If the party's damage in the first 30 s of a stand falls (`mplus-compare gather`), rule 4 is the first suspect.

## Merging

`git merge-tree` against i1903eg and i1903ek is clean; i1903ed, ef and eh conflict only as they already do with the merged base (generated rotation SQL; ed also in the cooldown planner), ee in one check file. Migration id 2026_12_21_12.
