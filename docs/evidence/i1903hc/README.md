# i1903hc: the Spirit of Hunger 245855 of the first gather (Den of Nalorakk, map 2825, +24)

Base `slice/i1903ha` (94d1a2b924b). Party runs 1-3 and 24 stored references were read offline; then three waves of six +24 parties
(bound 8), one per build, each ended after the first Spirit's stand. A wave of six shows mechanics, not survival.

## Answers

**Why `no_spot`.** Those rows are the members' posture (`BotPatrolOrders::StandSpot`), which asks two points, both at the tank. The stand's own
choice is `stand_patrol_none`: 51 spots asked, none clear, in 9 of 9 bounded parties. `stand_ground.txt` gives the reasons from the server's
sight and navmesh data: around the stand (4313,-5033) the patrol reaches all 51. It lies 1 yd from path 24585500, the reach is 33 yd and the
search ends at 25 yd. No spot there is refused by a pack or the navmesh.

**Is there any clear spot?** Yes, further out: (4278,-5018), (4348,-5028), 37-45 yd walked, or south at (4320,-5168) where the +5 to +20
references stand with the pack of route pull 5. Standing clear is still the wrong aim at +24:

| way | what the recordings say |
|---|---|
| stand clear | first deaths per 30 s at +24 with one Spirit 6% (0-5 others) and 10% (6-11), without 7% and 10%: no gain. The Spirit is then fought alone, 45-55 s more |
| wait for the patrol's far end | round trip about 105 s, clear for 58 s, and about 45 s of waiting |
| take it early with cooldowns | what all 5 references of +21 to +25 do: hit at 28-43 s of the key, 12-16 creatures, life 28-53 s. Our gather of 6-9 leaves packs on the way to it |
| **count it in the gather** | no time cost. Chosen |
| 12 and more others with it | 55% against 35%: this is what the bound must prevent |

**Why it was never counted.** The projection looked round the guide's stand (4303,-5033), where one clear spot exists (4281,-5020). The plan
then moves the stand to (4313,-5033), where none does. `patrols` was empty in every decision of party run 3.

**The Spirit's life** (`life.txt`, medians, M a second):

| | life | party damage | on it: single target + area | its share | creatures alive |
|---|---|---|---|---|---|
| references, first Spirit | 37.8 s | 6.98 | 0.31 + 0.62 | 16-18% | 14.5 |
| references, second Spirit | 60.2 s | 3.43 | 0.22 + 0.44 | | |
| ours, first Spirit | 76.9 s | 2.79 | 0.26 + 0.34 | 20% | 7.5 |

The largest part is the party's damage when it arrives (55-60 s, cooldowns spent, fewer creatures to cleave), not who strikes it. First hits
4.4 s against 2.6 s; its Feast heals it by about 8%.

**Feast of Misery** 1238687 / 1238725: 1.5 s cast, 5 s channel, five ticks on everyone within 60 yd without sight. No stored party interrupts
or stops it, and distance does not help. References start it at 90% health or more (15 of 16) with an absorb, 0 deaths of 16. Our killed Ferals
had 0.50-0.64 of their maximum health (Effigy stacks), no defensive, and two Spirits channelling at once.

**Two Spirits** (`two.txt`). The second one is mostly the off-route patrol 11000565 (path 24585501). The stand's choice is right there, 33-34 yd from
its path. Members walk into it: 2 of the 5 traced joins followed a guard order 35-39 yd out, the others the walk to the stand.

**Effigies with a second cast** (`effigies.txt`), +24, 12 of 92: 6 beside the stand (0.3 a stand, what gn expected), 3 left behind at the static Spirit 11000518, 3
after a death. The late ones beside the stand had 1.0 dealers ordered in the first 3 s, those that never cast 3.1.

## Changes

1. The projection asks for a joining patrol at the stand the plan will take, with the plan's own test (`TrimmedStand`, `ClearStandSpot`).
2. The joining patrol counts in the bound and in the projected length. It does not decide by the survival test (wave 2).
3. No guard caster and no kill-first creature away from the stack is ordered to a member while an unpulled creature, or a patrol's next 10 s, is in the way.
4. An Effigy beside the stand gets dealers by its own measured loss, not the stack's median.

## Waves (`waves.txt`, `decisions.txt`)

| | party run 3 | wave 1 (3, 4, and a 1 that did nothing) | wave 2 | wave 3 (final build) |
|---|---|---|---|---|
| creatures taken | 6 / 9 | 6 (one party 9) | 2 / 4 | 4 |
| first Spirit joins | 57 s | 64 s | 74 s | 66 s |
| its life, median / worst | 78 / 133 s | 77 / 94 s | cut off | 75 / 84 s |
| Effigies with a second cast | 5 of 22 | 2 of 19 | 3 of 12 | 3 of 17 |
| deaths round it | 4 | 0 | 1 | 2 |
| stands | 6 | 6 | 6 | 5 (jf fought none) |

- Shown: the patrol is named and counted (`5p`, `patrols 11000504:245855:34`) in 2 of 6 parties of wave 3. In the other 4 the gather of 4 is projected
  to end before the patrol is due.
- **Not shown: a shorter life of the Spirit. It is unchanged.** Fewer Effigy casts and deaths are a hint at most.
- **Wave 3 is not like for like with party run 3.** Its gathers are smaller because the survival test without the patrol, passed at 6 creatures in wave 1,
  failed there in wave 3 (end at 15.5 s, before the patrol is due). Between them only the learned rows changed; most likely it is 241813, whose `other_drop` rose to
  507-549k (seed 488k). This was not replayed offline.
- Not exercised: change 3. The second gather with patrol 11000565 lies after the window.

## What of gi and gn to take out

- **gi, "stand clear of the patrol", for the first gather: it cannot work** within its 25 yd search and is replaced by counting (changes 1, 2). Keep it for the
  later gathers, where it finds the right spot.
- **gn, "one priority enemy a stand": keep.** Our share of damage on the Spirit is not below the references'.

## The next party run must show

- `patrols` names 11000504 in first gathers projected longer than about 35 s, and creatures taken plus patrols never exceed the bound.
- Joins of 11000565 while another Spirit fights below 12 at +24 and 14 at +20 (runs 1-3), none within 6 s of a guard order.
- Effigies beside the stand with a second cast at most 0.3 a stand.

Take back change 3 if far Earthwhisper Tenders finish more casts than in party run 3, change 4 if single-target damage on the Spirit falls below 0.24M a second.

Readers are in `readers/`; they read pickles made by `../i1903gn/extract.py`. `ground.cpp`, `ground.sh` and `stand_ground.py` ask the server's sight and navmesh data offline.
