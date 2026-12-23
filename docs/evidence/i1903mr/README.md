# The Hoardmonger: who takes the mushrooms, the tank's spot, the stand beside the cone

Read offline: six pulls of The Hoardmonger 241812 (build 4e9c0cc22f70, 1161 s, four of them the reference group) beside eight logged +24 runs, and for the soak
replay the older stored pulls too. **No party ran on this branch.** It was built and booted, the SQL applied, and the four touched test files pass
(`tables/unit-tests.txt`). Raw files: `RAW-WINDOWS.md`.

## What it costs, idle seconds per 100 s

| | all | soaks | walk to the guide's spot | walk beside the cone | logs, all |
|---|---|---|---|---|---|
| Blood, 837 s | 14.3 | 5.6 | 1.8 | | 8.0, reference 7.2 |
| Elemental, 664 s | 12.1 | 1.7 | | 3.3 | reference 7.1 |

The five short pulls read before had 21.7 and 8.9 in all. Subtlety has 26.9 here, 10.3 of it moving with no walk row; not traced.

## Who touches the mushrooms (circles a set of Spoiled Supplies)

| | tank | healer | ranged dealer | melee dealers |
|---|---|---|---|---|
| reference (Blood, Holy) | 2.0 | 3.2 | 2.0 | Subtlety 1.0, Arms 0 |
| logs | Brewmaster 4.9, Guardian 4.8 | Restoration 1.7 | | Arms 0.4, Subtlety 0.5, Outlaw 0.3, Feral 0, Havoc 2.0 |
| ours, replay of the base over the stored sets, Blood group | 4.1 | 0.8 | 0.4 | Subtlety 1.3, Arms 0.4 |
| the same, Brewmaster group | 4.3 | 0.5 | | Outlaw 1.4, Feral 0.8, Arms 0.4 |

Tanks do run for them: the logs' touches lie at a median of 13 yd (Blood), 16 (Guardian) and 19 (Brewmaster) from the boss, the ranged and healers' at 25-27
(`tables/log_places.txt`). Idle seconds in the 6 s round a touch, ours: Arms 2.7, Brewmaster 2.5, Blood 1.9, Elemental 1.9, Restoration 1.2, Holy 0.2
(`tables/soak_idle.txt`; 6 to 56 touches each). The base sent Arms 45 yd and Subtlety 53 and 54 yd while the healer took few.

## The tank's spot

No logged tank stands at a pile. The boss leaps there from 11-30 yd off, 7 times of 24 from the middle, where the slam leaves him, and from the middle bone, meat and
mushroom are nearest in that order. One log took the mushrooms second. Our tank walked to a spot 12 yd from the middle; the boss, which waits after a landing until his target
is in reach and stands 10 s after Spoiled Supplies, did not come: 15 of 55 `tank_at` rows are out of reach, at 18-27 yd.

## The stand beside the cone

The stand was chosen anew whenever the boss moved 3 yd. He leaps to a pile and back within 5 s and strikes no cone there; Elemental and Restoration ran up to
39 yd after him and back. In the logs the reference's Elemental stands 10-26 yd from him (median 16), ahead of him as often as beside him.

## Corrections

| cause | correction | replay |
|---|---|---|
| `BotSoakPlanner.cpp` `TouchCost`: a yard of walk weighed 0.03 stacks and a dealer's lost casts one stack whatever the way | the seconds the way keeps a member from its work, by role (`AwaySec`, `AwayCostOf`) | `tables/soak_replay.txt`: seconds from work a set, Blood group 18.3 to 14.3 (16 sets), Brewmaster group 18.8 to 15.9 (179 sets); circles lost 0 and 0 |
| `PlanSoaks`: the tank took every circle it reached | one that keeps it away for longer than the touch costs another free member goes to that member | Blood 4.1 to 3.1 a set, Brewmaster 4.3 to 3.9 |
| `PlanSoaks`: a circle went to the best member free at that moment | it waits for one on its way to another circle when that one is cheaper and the free one can still come | Holy 0.8 to 1.6, Restoration 0.5 to 1.4 a set |
| `BotAITankStand.cpp` `UpdateTankAtOrder`: walked off from a boss that does not follow | the tank stays in reach, or goes back to him, while he does not chase or is in a cast (`BotTankAt::Follows`) | the 15 rows out of reach |
| both spots out of reach of the middle | moved into it (SQL 2026_12_28_50; `root-guide.patch` for the guide) | - |
| `BotAITankStand.cpp` `UpdateConeBossStand`: ring of 5 yd and off the front at all times | until 3 s before the cone a member keeps any place up to 17 yd out from the melee range (`BotConeStand::Keeps`); the slam's cast takes 4 s more | `tables/cone_replay.txt`: 2.0 of Elemental's 4.0 idle seconds per 100 s, 0.4 of Restoration's 3.8, lie on walks that no longer start |

## Limits

- The soak replay runs the real planner; members walk at 7 yd/s, nothing else moves them, and the health lost to the bellow is a fixed figure by specialization. The boss's place
  is the middle of the two melee dealers. The weights (2 for tank and melee, 1 ranged, 0.2 healer) were chosen on these same sets. It counts seconds from work, not damage.
- In the replay Elemental goes from 1.7 to 4.8 s a set and the healers from 1.2-1.7 to 2.9-3.9: work moves to them. Healers carry more stacks (most 3-4).
- The rule for the spots holds at every boss with a `tank_at` line: Nalorakk's tank now waits for the end of a cast before it moves on.

## Open

- The soaks stay the tank's largest cost (7.8 s from the boss a set in the replay, 9.4 before).
- Movement skills are not used on the way to a circle.
- Restoration and Elemental still walk when the boss leaps out of reach, now to the outer ring.

## Rows that show the corrections in a full key

- `controller.order` kind `soak` spell 1234740 `landed` by member: healer above 1.5 a set, Arms and Subtlety below 1; no `issued` row of a melee dealer with `distance` above 40
  while the healer holds none.
- `encounter.stand` kind `tank_at`: `in_reach` false only while he runs to the tank; `encounter.walk` why `tank_at` under 1 s per 100 s. Server.log: `leaps to the Bone Pile`, then Meat, then Mushroom.
- `spacing.posture` `cone_stand` carries `cone_due`: with false, `boss_yd` is above 25 or inside the melee range; fewer `encounter.walk` rows why `cone_stand`.
