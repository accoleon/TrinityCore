# i1903hn: the Brewmaster's first gather at +24, from the key's start to the pack together (item 1903)

Base `4326d098ecb` (slice/i1903hf). Reference 26582959 (Rq8vjW6TXLaMwYPA#1). Ours before: ga-gd (`i1903hf`, bound 11, 9 creatures), pe and pf (`i1903gz`, 17 forced).
Two waves of six +24 parties, `../i1903hf/den-key24.stage` with one `--suffix` each and `.bots dungeon gathermax <tank> 8`: na-nf on `b07ffa28741`, oa-of on `152880063de`.

**The new waves draw 6 creatures, ga-gd 9, the reference 17.** The bound asked for (8) takes 6. The seconds before the draw compare directly; the draw, the walk back and the losses do not.

## Where the seconds went

Seconds per leg, medians. The reference's log starts 9 to 10 s before the keystone timer (the countdown; the tank stands 44 yd from the Font until then), so its column is the log's time less 9.5 s.

| leg | reference | ga-gd | na-nf | oa-of |
|---|---|---|---|---|
| timer's start to the Ethereal Pyre used | about 2 | 9.3 | 3.4 | 3.5 |
| the pyre | 4 to 5 | 3.1 | 3.1 | 3.0 |
| waiting for the members to cross | 0 | 3.1 | 1.9 | 1.8 |
| to the first pack (473, 485) | 4.0 | 2.7 | 2.7 | 2.7 |
| to the second (520, 500) | 3.2 | 3.9 | 3.7 | 3.9 |
| the west packs (522, 527, 506; 510, 513) | 0, the Outlaw shoots them | 8.2 | 0, the Outlaw shoots 510 | 0 |
| the south pack | 2.4 | not chosen | not chosen | not chosen |
| turn back to stand | 5.0 | 6.0 | 0.5 | 0.4 |
| **stand, from the timer** | 21.5 | 36.4 | 15.5 | 15.4 |
| **90% of the pack within 8 yd** | 30 | 43.7 | 26.9 | 27.0 |

`legs.txt`, `together.txt`, `reference-tank.txt`, `reference-contacts.txt`.

## Causes

| question | answer |
|---|---|
| 1. the seconds before the draw | The party stood at the Font for the whole countdown, then walked 64 yd; the members used the pyre only once the tank was across |
| 1. the draw | The tank walked to the two west packs itself |
| no tagger in any plan | The guide line has the tags (`stand chain 12 party ... tag 510,513,527,506,522`). A trimmed gather leaves the stand's own pack out, so `MakePlan` moves the stand (10 yd, `stand_moved`), and that cleared `stand.Tags`. The same line stood where the stand moves to a Spirit of Hunger, which is why the 17-creature plans had none either |
| 2. 4 to 7 yd/s after the turn back | No slow: 7.0 yd/s is the run speed without a buff. Stampeding Roar was over and Tiger's Lust had been cast 4.9 and 5.1 s before the turn back in gb and gc (2.6 and 2.2 s in ga and gd). In gb the hazard escape also turned the tank back four times at one 2.5 yd Rotten Ground area on its way (1.9 s held), in gc 1.0 s |
| 3. speed abilities | Reference: Roar at the start, Roll at 2.2, 5.1 and 8.5 s, Tiger's Lust 1 s after the turn back, Wind Rush Totem 1.4 s after that. Ours: Tiger's Lust in the draw; the totem 3.4 and 6.6 s after the turn back or never, the shaman being 47 to 57 yd away with a range of 40 |
| 4. creatures met beyond the plan | Earthwhisper Tender 11000528 and Thornclaw Gatherer 11000508, 14 to 20 yd west of the moved stand: by the tank in ga, by the shaman in gb, gc and gd (`joined.txt`; the members' part is i1903hk's). In the new waves the tank woke them in nd and oa, both times after a Roll into the pack it turns back at |

## Changes

| where | what |
|---|---|
| `BotPullApproachOrders::MakePlan` | a stand moved 30 yd or less keeps the guide's tags |
| `BotPullApproachOrders::TaggerStops` | after the turn back a tag still goes ahead when its pack reaches the stand within 5 s of the puller |
| `BotPullChainOrders::GoTag`, `BotAI::UseTagWalkAbility` | the tagger's walk uses its speed abilities (Sprint) |
| `BotCrossOrders::TryCross`, `TankUsesLink`, `BotAIParty.cpp` | members in the mouth use the pyre as soon as the tank has used it |
| `BotKeystoneOrders` (`StartWalk`) | in the countdown the party walks to 44 yd from the Font, where the way out is a use link's object and no creature notices it there |
| `BotPullApproachOrders::GatherWalksThrough`, `BotAIHazard.cpp` | the tank's gather walk goes on through a ground area it leaves within 1.2 s |
| `BotGatherKit::SpeedPace` | with under 10 s of draw left Tiger's Lust waits for the walk back |
| `BotAIEncounterWalk.cpp` `GatherPartySpeed` | Wind Rush Totem from up to 56 yd, set where the shaman reaches |
| `BotGatherKit::LongLegYd`, `LastLeg` | no Roll of under 32 yd into the last pack to draw |
| `RangedDraw`, `GatherRing` | a cast refused during a Roll (result 215) is tried again after 100 ms, not 1 s |

## Waves

| | ga-gd | na-nf | oa-of |
|---|---|---|---|
| creatures planned / tags | 9 / 0 | 6 / 2 | 6 / 2 |
| tank's health lost in the draw, median (worst) | 46 (72) | 9 (19) | 0 (15) |
| lost in the 5 s after the turn back | 66 (94) | 9 (41) | 20 (39) |
| deaths to stand + 30 s | 0 | 0 | 0 |
| tag cast, seconds into the draw | none | 4.7 to 5.1 | 4.6 to 4.9 |

All 12 tags landed (reference: 4.2 s after its arrival), no `tag_skip` or `tag_late`, no swing at the Outlaw in 40 s. The two tagged creatures are the last to arrive, 9 to 17 s after the stand.
The last 5 s row is worse in the second wave than in the first; six parties do not tell a change from the spread, and no cause was looked for.

From the stand until 90% of the pack is within 8 yd takes 11.5 s in both waves (medians of the two columns above, subtracted), ga-gd 7.3 s, the reference 8.8 s: this part is slower than before. The two creatures the Outlaw tagged follow it 41 to 58 yd from the tank until 4 to 6 s after the stand; why they turn to the tank so late was not found.

Builds: the task allowed two. Four were made: `b07ffa28741` (first wave), `ce5f335fd72` (no wave), `152880063de` (a comment only on top of it, second wave) and `754f850234f` (no wave). The slice's `bots.conf` lacked five `Bot.Dungeon.*` keys the base code reads; they were added with their default values before the second wave, so the first wave ran on the same values.

## Not exercised

- `754f850234f` (`LastLeg` counts only creatures left to draw) is built and booted, not run by a party. On `152880063de` the rule did not act in oa and ob: the leg of a straggler that had joined still followed.
- With 6 creatures the turn back is 10 to 29 yd from the stand: Tiger's Lust was never cast in the draw or on the walk back, no tag began after the turn back, and no row shows the walk through a ground area.
- The tagger's second pack (522, 527, 506) is not in a gather of 6.

## Left

- The tank waits 1.8 s for the members after the pyre; the reference's walks on at once. Its members arrive within the 2.7 s to the first draw, but Stampeding Roar needs the Feral beside it.
- A gather with a Spirit of Hunger still moves its stand to it (88 yd for the 17), and there the tags are dropped. The reference brings the Spirit to the guide's stand.
- The tagger does not use Grappling Hook.

## What the next party run must show

| observable | expected | take it back when |
|---|---|---|
| `navlink.cross` hop of the tank | 4 s or less from the timer | a member pulls during the countdown |
| gathers of 9 and more: `stand_plan` tags | 5, tag casts near 5 and 10 s | the Outlaw dies on the way, or `tag_late` in most parties |
| tank's speed in the 5 s after the turn back | 10 yd/s or more, `Tiger's Lust` with pace `regroup` | swings from behind as in gb and gc |
| `avoid.hazard` claims of the tank between `begin` and `stand` | none for Rotten Ground | health lost to 1297701 above a tick or two |
| Roll on the last leg | none under 32 yd | 528 and 508 still join through the tank |

## Merge note

Functions changed: `BotPullApproachOrders::{MakePlan, TaggerStops, Execute}`, its `RangedDraw`, `GatherRing`; `BotAI::{UseWalkAbility, UseGatherWalkAbility, UpdateCombatHazardAvoidance, UpdateInstanceParty}`, `GatherPartySpeed`; `BotCrossOrders::TryCross`; `BotPullChainOrders::GoTag`; `BotKeystoneOrders::Execute`; `BotGatherKit::SpeedPace`.
New: `GatherWalksThrough`, `DrawLeftSec`, `LastLeg`, `CastRetryMs`, `StartWalk`, `BotCrossOrders::{TankUses, TankUsesLink}`, `BotAI::UseTagWalkAbility`, `BotGatherKit::LongLegYd`, `BotPullApproach::WalksThrough`, `BotDungeonPrepRules::EdgeOnWay`, `BotPullChainRules::{KeepsTags, TagsLate}`. No SQL and no configuration key.
i1903hk works on the members' walks (`BotPullChainOrders`); here only `GoTag` is touched there.

Offline tests: 748496 assertions in 684 cases pass. Boot: `Missing name` 0, FATAL 0.
