# i1903wk: freeing a held member across an area's edge

Den of Nalorakk +21, the ridge pack from the first pull to Sentinel of Winter's. The stages are `../i1903vr-tomb/set-a.stage` and `set-b.stage`, the control is i1903vr's 28 fights of the same parties.

| round | build | stage | parties at once | map threads | world tick median / p95 / max | server stalls |
|---|---|---|---|---|---|---|
| a | 70ee5e43830 | set-a | 14 | 4 | 7 / 130 / 271 ms | 43 (each party's counted): the first 17 s of the keys, and one of 2.4 s at second 402 to 420 |
| b | 70ee5e43830 | set-b | 14 | 4 | 2 / 37 / 90 ms | none |
| c | **229783b1aa7** (the branch's code) | set-b | 14 | **8** | 1 / 19 / 47 ms | none |
| i1903vr a, b | 6ff8ded00c3 | set-a, set-b | 14 | not read, the slice is gone | 1 / 38 / 65 and 1 / 65 / 98 ms | none |

No death falls in or after a stall. Round a's check of the bots gave no answer (five parties were first read after their key had started). Round c is **14 fights, not 28**, and differs from the control in the thread count too.

## Result

| check | i1903vr (28) | rounds a, b (28) | round c, corrected (14) | |
|---|---|---|---|---|
| deaths, at most 1 in 28 | 2 | **2**, no wipe | 0 (p 0.44 against the control) | **missed** in a, b; c is too small to show it |
| held and hit by Pulverize with Blessing of Freedom ready, its caster free | 2 | 0 (p 0.49) | 0 | met |
| freeing casts refused at an edge | 10, one followed by another cast for the same member | 0 (p 0.001) | 0 | met, but see "Not proved" |
| walks of a freeing cast's caster | - | **0** | **0** | the new walk never happened |
| Spirit Walk ready as a Tomb holds the Elemental, at least 60 % | 38 of 126, 30 % | 77 of 125, 62 % (p < 0.001) | **31 of 64, 48 %** (p 0.017) | **missed** by the corrected build; logs 34 of 57, 60 % (p 0.27) |
| party's damage while the Avatar lives | 2.15 M/s | 2.12 (p 0.21) | 2.17 | unchanged; logs 2.85, at +20 to +22 2.55 |
| the Avatar's life | 91.6 s | 93.3 (p 0.60) | 89.8 (p 0.58) | logs 86, at +20 to +22 76 |
| pack, Avatar's first blow to the last kill | 145.5 s | **154.7 (p 0.029, longer)** | 139.0 (p 0.51) | |
| the same without the Terra Rumbler | 97.4 s | 99.4 (p 0.51) | 90.0 (p 0.44) | |

## The two deaths came from this set's first build

70ee5e43830 kept Spirit Walk unless a Pulverize was about to hit its owner. The reason given was that the party breaks most prisons. That does not hold for a member away from the party:

| | `kb qf` | `kb qc` |
|---|---|---|
| second of the key | 284.0 | 258.7 |
| member, killer | Elemental, Glacial Tomb's damage (190 k every 2 s) | the same, with Rumbling Ward (107 k) |
| health at 8, 6, 4, 2 s before | 33, 71, 54, 36 % | 58, 30, 46, 19 % |
| yards to tank, healer, Avatar | 82, 74, 77 | 53, 43, 48 |
| Spirit Walk | ready, kept | ready, kept |
| Astral Shift 108271 | 100 s left | ready (no use in the key) |
| Lay on Hands 633 | ready, healer out of reach | ready, healer out of reach |
| Forbearance | none | none |

Three holds began out of the healer's reach with Spirit Walk ready in rounds a and b, it was pressed in none, two of the members died. The control had no such hold (Spirit Walk was spent).
229783b1aa7 presses it at once when the healer does not reach the member or its health is at most 50 %. In round c no hold began out of reach with it ready, so **the correction is shown by its unit test only**.
The tank pulls the Avatar while a member stands held 40 to 50 yd behind; that is older than this set and not changed.

## What was changed

| rule | file | seen in play |
|---|---|---|
| A caster whose freeing cast an area's edge bars walks over it when the member can still leave the strike (walk + 2.6 s), or is held outside its shelter and the way is at most 3 s | `BotRootBreak::WalksTo`, `Answers`; `BotRootOrders::Plan` (`root_walk`); `AddFreeCrossings`; `BotAI::CanCross` lets it pass the jailer's own cast area | no |
| A free self cast with 45 s recovery or more waits until 4.5 s before the strike; at once outside the shelter, out of the healer's reach, at 50 % health or less | `BotRootBreak::SpendsOwn` | yes: 50 of 55 orders with the strike 4.5 s or less away |
| A walk spell that ends roots is kept while a creature that imprisons is in the gather or the next two pulls of the route | `BotPullApproachOrders::JailerAhead` | yes: 0 uses before the Avatar in 42 fights, 22 in the control's 28 |
| The shelter the tank and healer are in stays theirs when the strike over it lands no later than 4.5 s into the hazard | `BotShelterPlan::ServesInTime`, `SharedOf` | the split was not seen again (below), too rare to show |

## Do the shared shelter and healer reach rules (i1903vn) send members apart?

Yes, one of them. i1903vr's build held them as well: it wrote 27 `shared` rows.
- `BotShelterOrders::SharedOf` counted a Pulverize over the party's shelter as ground that stays. The tank was sent from 12 to 10 with the cast about to land (`tables/shelter-moves.txt`): `wa zg` 881.1, `wa zk` 1185.9, `rb bb` 368.5, 60 to 68 yd of way, members up to 46, 26 and 34 yd from the healer in the next 12 s.
  In `wa zg` the order turned back 1.3 s later and the Elemental died at 892. Corrected. A `shared` or `tank` order during a Pulverize: 3 parties in 42 fights before, 0 in 42 now (p 0.12, one-sided).
- `wa zg` 838, the Arms Warrior alone in shelter 10 (`via=healed`): the party's shelter was too far for it to reach in time (`JoinLateMs`), and 10 lies within 30 yd of it. The healer's ring bars heals across its edge, which `HealedShelter` does not count. Its other choice was a longer walk through Harsh Winds, so this was **not changed**.
- Round c has one of that kind: `kc be` 357.2, the Subtlety Rogue sent to 10 (`via=own`), 59 yd from the healer. Nobody died.
- No row was found in which a healer reach rule held the healer back from a prisoner. That is an absence in the rows read, not a proof.

## Damage

Nothing was changed for it, and it did not change. The differences to the logs, from 28 fights of i1903vr (`tables/damage-before.txt`, `by-time-before.txt`, `around-pulverize-before.txt`):
1. Our dealers leave Pulverize 1 to 1.5 s earlier and stand 7.5 to 11 yd from the pack's middle for 8 s after it (logs 5 to 8).
2. The Elemental's opening: 2.5 casts in 5 s at seconds 10 to 20, logs 6.2 and 4.2; it stands 12 to 18 yd from the middle.
3. The Subtlety Rogue uses 16.5 finishers a minute, logs 22.1.
What causes these in the code is not proved.

## Not proved

- **The walk.** Its unit test passes; it was ordered in none of 42 fights. `tables/walkable.txt` lists the 12 holds with a moment in which the healer was free, Blessing of Freedom ready, a Pulverize 2.6 to 10 s away and the ring's ticks on one of the two only (a proxy for the edge). None of the 12 was hit.
  7 ended or got an ordinary Blessing of Freedom within 0.9 s. `kb qf` 292.5 is no case, its member had died at 284.0. `kc be` 349.6 was given one 0.1 s later. `ka md` 410.1 had 3.6 s left for 20 yd, too late. `kb qc` 255.2 stood 43 yd away: **the walk covers only a prisoner within the spell's range**, so a member farther off gets none.
  `kc qc` 350.3 (Arms, 5 yd, held 2.9 s) should have been a case and got no walk; the cause was not found.
- **The fall in refusals is not the walk's.** It fits the base's reach check (3fd452599e9), first played here.
- That the corrected build keeps deaths at 1 or fewer in 28.
- Why the pack took 9 s longer in rounds a and b.
- `Astral Shift`: why the Elemental of `kb qc` did not press it was not read.
- `kc qa` had no fight for the first 427 s of its key; the cause was not read.

`tables/*-before` are i1903vr, `*-ab` rounds a and b, `*-c` round c. Checks on 229783b1aa7: `unit-tests.txt`, `tidy.txt`, `sql-check.txt`.
