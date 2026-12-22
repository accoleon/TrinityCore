# i1903fi: what a large gather needs, and what BotGatherCapacity says of it

Offline run: no party was staged. The clock and the gather sizes below are projections. The replay is of recorded gathers.

## Result

- `BotGatherCapacity` refused large gathers mainly for two reasons that are defects: the healing capacity was learned from
  fights that asked for little, and a spike had to fit into a member's whole health with no healing counted.
- With the corrected model our median +24 party is projected to take route pulls 1-9 in two gathers (7 and 11 creatures)
  and 10-12 in one (17), not in six and three.
- **The task's test on the reference is met only in part.** The reference's first gather lives in the model at 365k healing a
  second (its own best 20 s), not at our seed of 245k. With route pulls 10-12 joining, it lives only at `KILL_MARGIN` 1.0;
  the server keeps 1.5, where the tank ends at 94 s.
- **The new rule is weak on large gathers without a Spirit of Hunger 245855**: it allows all 46 recorded gathers of 8 and more
  creatures without one, 10 of which were lost.

## The need and the answer side by side

k a second. Reference: Rq8vjW6TXLaMwYPA#1, +24, 20-235 s (`need.txt`, by 10 s there). Ours: seconds with 7 and more creatures
alive in the recorded gathers (`ours_need.txt`).

| | reference | ours, 7+ |
|---|---|---|
| tank's health lost (after absorbs) | 359, of it Stagger 161 | 163 |
| others' health lost | 256: Razor Dive 132, Feast of Misery 64, Rotten Supplies 48, Rotten Ground 13 | 150 |
| tank's own healing | 245: Celestial Fortune 57, Vital Flame 51, Imperial Brew 51, Leech 32, Gift of the Ox 28 | 115 |
| others' own healing | 157: Leech 46, Fueled by Violence 19 | 72 |
| healing from another member, on tank / others | 90 / 105 | 44 / 63 |
| the healer in all, and with overhealing | 248, 331 | 127, 247 |
| absorbs, tank / others | 78 / 30 | not read |

- Lowest health in the reference: tank 15%, another member 8%. It is not a comfortable gather.
- **Stops are not the answer** (`stops.txt`): the reference uses 0-3 area stops a minute, ours 2-6. Creatures' swings per second do
  not fall with the gather's size. So no stun scheduler was built.
- **Interrupts are**: in the reference 1 of 29 Earth Bolts finished (945k each). Ours interrupted 5289 of 7093 (`kicks.txt`).
- **Kill order** (`kill_order.txt`): in all five references the Yearlings die first, then the Spirit, then the rest nearly together.
- **Cooldowns** (`cooldowns_ref.txt`, `cooldowns_ours.txt`): the reference casts nearly all majors, Bloodlust and the potion
  at 30-40 s, Fortifying Brew, Healing Tide and Rallying Cry at about 60 s.
- Not measured: damage avoided by moving; what each creature lost to stops one by one. For the other references the healing
  before the first boss is not cached except 26582959, so their answer side is incomplete.

## The model's defects and the fixes

The projected fight is now `BotGatherProjection.h`, free of units. The offline tests and `project.cpp` (the replay here)
compile that same file.

| defect | what the data says | fix |
|---|---|---|
| The healing capacity (153k seed, 204k learned) was what small fights asked for. | Given follows need: 20 s windows needing 317k got 249k (`saturation.txt`). | The seed is the healer's model rate x 4.8 (245k), from windows that fell short. `HealingSeen` learns a limit only from such windows. |
| The largest spike had to fit in the health with no healing. Feast of Misery is 1.337M, a damage dealer has 1.0-1.1M: every gather with a Spirit was refused. | Median over 5 s: 1.10M hit, 282k net (`spikes.txt`). | `SpikeLine`: the spike less 5 s of own and shared healing. |
| Own healing was a fixed share of the loss. | It follows damage dealt (`own.txt`). | `OwnHealing`, learned per party. |
| The tank lost at the full rate during the draw; all packs hit from the first second. | Reach .09-.10 in the draw, .25-.48 at the stand (`draw.txt`). | Share during the draw; packs arrive along the walk. |
| The first spike counted from second 0. | The Spirit's lands 9.8 s after contact at the earliest tenth (`first_spike.txt`). | `bot_gather_incoming.spike_from_s`. |
| A death in a small fight lowered what the party may gather. | | Samples after a death are not added. |
| Damage dealers struck the creature with the most health first. | Kill order above. | They strike a creature whose spike takes a whole pool first (`BotAIAssist.cpp`). |

**The reference in the model** (`reference.txt`), route pulls 1-9: old rules, a member ends at 6 s at every healing value. New rules:
a member ends at 9, 10 and 12 s at 153k, 204k and 245k; the tank ends at 110 s at 308k; all live at 365k.

## Gather sizes, median +24 party (`sizes.txt`)

| | route pulls 1-9 | 10-12 | s |
|---|---|---|---|
| merged rules, 204k | 3, 2, 2, 8, 2, 1 (+7 joins the first) | 10, 3, 4 | 350 + 216 |
| this branch, 245k | 7, 11 | 17 | 199 + 121 |
| this branch, 204k | 5, 12, 1 | 17 | 230 + 121 |

What limits it next: the Spirit's spike on a damage dealer. The next larger first gather (9 and the Spirit) ends one at 72 s.

## Replay and balance (`replay.txt`)

939 recorded gathers, which include the 564 of i1903eu's `spike_rule.txt`. Allowed of fought. "Lost" is a wipe, a reset or 3 and more deaths.

| | clean | 1-2 deaths | lost |
|---|---|---|---|
| merged rules 153k, all | 521/755 | 20/92 | 14/91 |
| this branch 245k, all | 737/755 | 76/92 | 51/91 |
| merged rules 153k, 8+ creatures | 2/33 | 2/9 | 1/37 |
| this branch 245k, 8+ creatures | 33/33 | 6/9 | 13/37 |

- The new rule refuses 40 of the 91 lost gathers, the merged rules 77. Of 8 and more it refuses 24 of 37 and takes all 33 clean ones.
- The constants were set on these same archives, so this is not an independent check. The builds are older than the merged fixes.
- Lost share of the gathers it allows: 1-4 creatures 3%, 5-7 1%; with a Spirit 10% and 10%; 8+ 22%, with a Spirit 50% (3 of 6).
- Balance to the end of route pull 12: 566 - 320 = 246 s less fighting. By these shares both plans expect about 0.5 lost gathers, because
  the merged plan fights nine times. At 60 s a loss the gain is gone at about 4 more losses a run. The 17-creature gather is
  outside the record: only 2 gathers of 12+ without a Spirit exist, both clean.
- A larger spike reserve was tried (`reserve.txt`): x1.15 avoids 9 lost gathers of 5-7 with a Spirit but refuses 31 others, and forces
  route pull 1 again. Not taken.

## Projected clock (`clock.txt`)

i1903ex's simulation with the server's projection, route pull 12 dead at (median, 10th-90th): merged rules 734 s (657-817), this branch
535 s (477-604), with i1903ex's overlap 370 s (320-444). Seconds with one or two creatures alive 460, 190, 64.
It has no deaths, wipes or cooldown use, so it is a lower bound. The healing values (204, 245, 290k) are assumed, not drawn from a run.

## For the merge

- Conflicts with `slice/i1903ex` in `BotGatherCapacity.cpp/.h` and `BotDungeonMgrPuller.cpp`; with the current `slice/i1903ea` in `BotGatherCapacity.cpp/.h` and the
  generated rotation SQL. `poolsNow` becomes `Body::Pool` = the member's health now. `ProjectBeside` must be given `drawn`, not `fit`.
- The characters migration is 2026_12_21_08: `slice/i1903ea` already has a 07.
- `BotCooldownPlan::MemberHealPerSec` reads the same capacity: healing per member rises from about 56k to about 89k there.
- No guide change.

## What one party run can check

1. `Group.pull.capacity` rows: creatures per gather at route pulls 1-12 (projected 7, 11, 17) and `party_heal_peak`, `party_heal_limit`, `tank_own`, `other_own`.
2. `party_heal_limit` against 245k: under about 200k the seed is too high.
3. Lost gathers of 8+ creatures: more than 1 in 4 means the rule is too bold.
4. Route pull 12 dead near 535 s; the Spirit dead before the Strikers.

    sqlite3 -readonly <archive> "SELECT run_id, t, payload FROM event WHERE subsystem='Group' AND feature='pull' AND type='capacity' AND json_extract(payload,'$.result') IN ('decide','learn','outcome')"
    tools/mplus-compare/mplus-compare all --ref 'Rq8vjW6TXLaMwYPA#1' --ours <archive> --out DIR

## Reproduce

`build.sh` builds the replay libraries, `extract.py` reads the archives into `/tmp/fi`, then each `X.py` writes what `X.txt` holds.
`merged-rules.h` holds the merged rules for the "old" rows. `clock.py` reads `overlap_sim.py` from `slice/i1903ex`.
