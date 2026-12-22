# i1903dj - The Hoardmonger at +24: raid cooldowns planned into the bellows, personal defensives held for them

Readers: `defs.py DB RUN_ID` (per party's first pull: the Ravenous Bellow landings, each raid cooldown and defensive cast in
seconds from the pull, the bellow deaths per bellow); `../i1903dh/hoard.py` (pulls, deaths by spell, boss health at the end).

Staging: `../i1903cx/den-key24.stage --suffix <x>` for nine parties, then `atboss*.stage` (`.bots atboss Viadok<x> 10 6`) once
the keystones run; each wave ends with `logout-*.stage`. The parties walk the route trash after `.bots atboss` before they
pull The Hoardmonger (`why gather`, the `PickRoutePull` route pulls whose boss is The Hoardmonger), about 7 minutes.

- `wave1-defs.txt`, `wave1-hoard.txt`: build 1fedf93f791 (run_id 4), eight first pulls (party pf never pulled).
- wave 2 (build 3f3776c7b5a) was ended before its pulls: the second row of a heavy window was cancelled as `window_gone`
  at once (read in wave 1, party pa: Rallying Cry planned with Spirit Link Totem, cancelled 0.1 s later, then spent by the
  reactive planner on a raid_cooldown window at 17.8 s). Fixed in aad9e12d8c1.
- `wave3-defs.txt`, `wave3-hoard.txt`: build aad9e12d8c1.

| | i1903dh wave C (24 pulls) | wave 1 (8 first pulls) | wave 3 (6 first pulls) |
|---|---|---|---|
| kills | 0 at +24 | 0 | 0 |
| Ravenous Bellow deaths / pull | 47 / 24 = 2.0 (42 at the second bellow) | 14 / 8 = 1.75 (12 at the second, 2 at the third) | 23 / 6 = 3.8 (all at the second) |
| boss health at the wipe, median | ~75% | 73.0% (61.4-81.8) | 82.2% (78.5-90.1) |
| Rallying Cry | 16-17 s (reactive) | 46 s in 2 (planned to the second bellow), 35-37 s in 3, 16-19 s in 3 | 4-5 s in 6 of 6 (planned to the first bellow) |
| Survival Instincts | 20-25 s | 7-8 s in 4, 20-74 s in 4 | 7-8 s in 5, 20.5 s in 1 |
| Die by the Sword | 20-25 s | 8-10 s in 8 | 8-13 s in 6 |
| Healing Tide Totem | 46 s in 19 of 24 | 4-8 s in 4, 17 s in 4 | 4-5 s in 2, 15-17 s in 2, 45-46 s in 2 |

Wave 3 read: the learned Ravenous Bellow weight (1.69-2.06M on one member) is above 0.6 of the full party's mean health,
so the first bellow (9 s) takes two raid cooldowns (Rallying Cry and Spirit Link Totem) at the pull and the second bellow
(50 s) is left with Spirit Link Totem at most. The first bellow lands on full health and is survived in every pull; the
second, after Spoiled Supplies (30 s), kills. A weight-against-health rule picks the wrong bellow; the second cooldown has to
go to the window the party meets hurt (projected health at the window, not now) or a later window of the same event.
Personal defensives: `defensive_held` moved Survival Instincts and Die by the Sword from 20-25 s to the first bellow (the next
window at the time), the same spend-early pattern; the reference spends them at the second.

## Waves 4 and 5: projected party health per window

Rebased onto bots 231d7bab2d1 (i1903di and i1903dk landed). Build eaab71bd56f (wave 4, run_id 8, parties sa-si) projects each
window's party health (health now, the gather lane's learned party healing shared per member up to the mean maximum, less
the earlier windows' damage), takes the windows nearest lethal first, a second raid cooldown where the damage is 0.6 of the
projected health, and marks a window met at full health before any raid damage of the pull `fresh` (no raid cooldown, the
raid cooldowns and personal defensives held through it). Build aac46d1dbf3 (wave 5, run_id 9, parties ta-ti) keeps a fresh
window held to its end after its boss event ran (wave 4: the reactive raid_cooldown window spent Healing Tide Totem at the
first bellow once the event left the EventMap).

`wave4-defs.txt`/`wave4-hoard.txt`, `wave5-defs.txt`/`wave5-hoard.txt`. The readers list 7 first pulls per wave (sd, sg in
wave 4 and ta, td in wave 5 have no first pull in the readers' output; td/ta parties spent Spirit Link Totem and Rallying Cry
on route trash before the boss, `encounter:false` casts).

| | i1903dh wave C (24) | wave 1 (8) | wave 3 (6) | wave 4 (7) | wave 5 (7) |
|---|---|---|---|---|---|
| kills | 0 | 0 | 0 | 0 | 0 |
| bellow deaths / pull | 2.0 | 1.75 | 3.8 | 12 / 7 = 1.7 (8 at the second, 4 at the third) | 15 / 7 = 2.1 (11 at the second, 4 at the third) |
| boss health at the wipe, median (first pulls) | ~75% | 73.0% | 82.2% | 74.1% (52.8-84.8) | 75.5% (64.8-88.9) |
| Rallying Cry | 16-17 s | 46 s in 2 | 4-5 s | 45-46 s in 5 of 7, 34.8 s in 1, none in 1 | 45.5-45.8 s in 3 of 7, none in 4 |
| Healing Tide Totem | 46 s | 4-17 s | 4-46 s | 45-46 s in 3, 9-10 s in 4 | 45.7-46.9 s in 5, 8.0 s in 1 |
| Spirit Link Totem | - | - | 4-5 s | 46-58 s in 3, 8-10 s in 3, none in 1 | 6.5-9.7 s in 7 of 7 |
| Survival Instincts / Die by the Sword | 20-25 s | 7-10 s | 7-13 s | 7-10 s | 7-10 s |

Read: every plan now goes to the second bellow (Healing Tide Totem and Rallying Cry, `cooldown_plan` rows `fresh` at the pull,
`plan` at eta 40 s). The cooldown still spent at the first bellow is Spirit Link Totem through the reactive **group_deadly**
window (wave 5: every first-15 s Spirit Link Totem fire is an order with driver `group_deadly`; wave 4's first-bellow Healing
Tide Totem were `raid_cooldown` reactive orders, closed by aac46d1dbf3). Survival Instincts and Die by the Sword stay at the first
bellow through the kept `projected deadly now` exception of `defensive_held` (the first bellow projects them deadly).
