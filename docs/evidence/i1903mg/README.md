# The damage dealers' idle walks

Base slice/i1903lp 3e3222798dd with two commits of slice/i1903lx. Read offline from the stored parties of i1903ks and i1903ky (Arms, Elemental; Outlaw, Feral)
and eight logged +24 runs. Checked by the build, the unit tests and one boot; **no party run**. M = idle seconds times the dealer's own damage a second.

## The logs beside ours (`tables/logs-beside-ours.txt`), idle seconds per 100 s of combat

| | Arms ours / logs | Elemental | Feral | Outlaw |
|---|---|---|---|---|
| trash, all idle | 17.8 / 16.1 | 15.2 / 19.4 | 25.6 / 18.2 | 22.7 / 16.8 |
| of it walking | 13.2 / 15.5 | 8.5 / 17.2 | 20.7 / 15.3 | 17.5 / 13.3 |
| of it standing | 4.3 / 0.3 | 5.7 / 1.5 | 3.8 / 2.0 | 4.5 / 2.7 |
| round an own kick | 1.2 / 2.0 | 0.7 / 4.4 | 3.1 / 3.1 | 1.5 / 3.0 |
| 4 s after the target's death | 1.0 / 0.6 | 0.6 / 0.7 | 1.8 / 1.2 | 2.0 / 1.3 |
| round a boon | 0.1 / 0 | 0.1 / 0 | 1.0 / 1.3 | 0.9 / 0 |
| The Hoardmonger | 9.7 / 3.3 | 10.6 / 7.1 | 18.0 / 9.4 | 16.0 / 6.7 |

Only Feral and Outlaw walk more on trash than the logs; all four stand more. Ours kick less than the logs (a half to a quarter as often), so the kick row is not
like for like. The logs carry no reason for a walk: way orders, no target and the steps out of Rotten Ground have no logged figure of their own.

## Causes, corrections and what the stored rows say of them

The seconds are the idle time inside the stretches the changed rule covers: an upper bound of what it saves, not a forecast. The rows overlap and do not add up.

| cause | rule found | correction | stored seconds covered |
|---|---|---|---|
| Rotten Ground, returns within 1.5 s | the melee ring accepted a spot 0.5 yd off an area, `UpdateMeleeGroundWalk` ran along its very edge, the escape starts there again; an escort's walk of over 60 yd went straight through | 1.25 yd off first, 0.5 yd when no spot or way is clear at that; a longer walk is planned to a point on it; no clear spot: another creature in reach is struck | 505 s, 185 M after the first return (`replay-idle-by-rule.txt`); 85 % of the Rotten Ground returns' idle was 2.75 yd or more from the centre (`replay-reach-and-edge.txt`), where the offset clears them |
| walks of the way lane, the escape and the escort | the layer returned before the assist: nothing in reach was struck | a dealer strikes what is in its reach, its feet unchanged | a party dealer struck within 5 yd (33 yd for a caster): way 159 s 63 M, escort 137 s 67 M, escape 503 s 190 M on trash and 164 s 29 M at bosses |
| who escorts a caster | the nearest member by distance, whatever its interrupt's range | the shortest walk to the interrupt's range; one already in range and sight goes first | the escorts' idle is 428 s, 215 M; the share is not replayed (the caster's place is not stored at the choice) |
| an ordered creature nobody fights | taken by the order and dropped by the assist every update | set aside for 2 s for another creature in reach, the order refused | 266 s, 40 M, all in one party (`drop-attack-loop.txt`) |
| Hearty Bellow's throw | `UpdateFightWalk` asked for an ability toward the landing point: Heroic Leap away from the boss in 27 of 43 Arms throws, no way back for Outlaw in 38 of 41 | a thrown melee dealer asks toward its victim; Grappling Hook moves the rogue (it was a dummy) and is a row of the table | idle in the 8 s after: Arms 1.5 s (logs 0.3), Outlaw 2.7 (0.5): 52 s 10 M and 90 s 16 M if they reach the logs. Feral 1.9 (0.8) hardly gains: its talents have no Wild Charge |

Not corrected, with the reason:
- **No target**: of the 508 s most is no fight (a wipe's recovery, Loa Speaker Nanea leaving); after a death the next target comes in the same update (`tables/no-target.txt`).
- **Way orders** themselves: the stored cases wait for a patrol or go round an unpulled pack. Only the strikes meanwhile are new.
- **Boons and errands**: the idle is at the logs' level, and dealers do them in the logs too.
- **The Hoardmonger's soaks** (182 walks, 191 s idle, `tables/soak.txt`): the planner already weighs walk, health and stacks; whether the logs' dealers soak was not read.
- **The Hoardmonger's chases** and the steps out of Bonespike Slam's cone: the boss walks 30-50 yd and the members follow; not traced to a rule.
- **A single target wholly inside an area**: the member still walks in and is taken out.
- **Sentinel of Winter and Nalorakk**: above the logs, not traced.
- Grappling Hook's pull speed (`jump_charge_params` 541, 45 yd/s) is a chosen value, not a measured one, and the hook was not cast on a server.

## Events to read in a party run

- throws: `Combat.encounter.move_ability` with `why` "thrown" and `result` "ok" after `Combat.knockback.started`; `no_ask` "thrown" in `Combat.encounter.walk`.
- ground: `Combat.avoid.hazard` within 1.5 s of its "clear" (`readers/pp.py`); `Combat.spacing.posture` "ground_turn" and "ground_walk".
- strikes on the way: `Combat.target.assist` with `aided` "held_spot" while `owner.claim` is way, hazard or kick; `readers/replay2.py` for the idle left.
- set aside: `Combat.target.set_aside` with `why` "ground_ring" or "not_open"; `readers/loop.py` finds no loop.
- escorts: the escort order's member against the others' distance; idle in `UpdateCasterEscort`.

`readers/unit-tests.sh` built and ran the four touched test files in the slice's builder (`tables/unit-tests.txt`).
`tables/boot-errors.txt` compares the boot with live.
