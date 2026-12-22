# i1903gd: the damage of the Restoration Shaman in a Den of Nalorakk key

Offline: no party was staged. Base: `slice/i1903ea` at 17d7ee7f50e with `slice/i1903fs` (3d088692296) merged. Nothing here was seen on a
running party; the gains are replays of recorded fights.

**Result.** The healer is a small lever. Its damage is behind the references only at the bosses (28 against 44 to 52 k/s at The
Hoardmonger). The changes are worth about 12 to 24 s of a +24 key and 9 to 16 s of a +20 key in the simulation. A +24 key stays out of time.

## Where the damage goes missing

Ours: 36 parties of the newest archives (i1903dj, dn, dm). References: +24, +25, +22, +19, +18, +17 as stored, and two more +25 runs
(`7gZwzt2h9YMVcFTQ#4`, `2hWPTdbq1fjvVR6H#24`, columns +25b and +25c). k/s of the healer (`where.txt`):

| place | +24 | +25 | +25b | +25c | +22 | ours |
|---|---|---|---|---|---|---|
| 1 creature | 44 | 27 | 27 | 28 | 37 | 40 |
| 2 to 4 | 37 | 38 | 43 | 35 | 53 | 80 |
| 5 to 9 | 53 | 62 | 72 | 70 | 85 | 109 |
| 10 and more (ours: 141 s only) | 92 | 91 | 120 | 107 | 136 | 78 |
| The Hoardmonger | 49 | 45 | 52 | 44 | 50 | 28 |
| Sentinel of Winter / Nalorakk | 58 / 59 | 64 / 53 | 66 / 39 | 63 / 46 | 73 / 81 | no pull recorded |

So the 0.67 of the whole key is not a gap in trash below ten creatures. At The Hoardmonger the 16 to 24 k/s are:

| part | ours | +22 to +25 | cause |
|---|---|---|---|
| Acid Rain | 17 k/s, 45 hits a minute | 20 to 33 k/s, 52 to 95 hits | the four runs at +24 and +25 fight added creatures there; at one target the hit rate equals +22 to +17. Not a healer defect |
| Lava Burst | 1.8 k/s, 0.9 casts a minute | 7.2 to 11.8 k/s, 2.9 to 4.4 casts | rows, and the amount below |
| Flame Shock | 1.7 k/s | 2.3 to 3.2 k/s | rows |
| Lightning Bolt | 0.2 k/s | 0.9 to 4.2 k/s | rows; not raised here |

- **Rows.** The old damage rows stood behind every heal and needed nearly everybody at full health. With the lowest member at 80 to 90%
  ours casts 0.4 damage spells a minute, the +22 to +25 references 7 to 28; at 60 to 80% 0.3 against 5 to 11 (`need.txt`).
- **Idle time is not the cause.** Free seconds at the boss: ours 12%, +22 to +25 7 to 15% (`need.txt`; a heal without a cast time row
  counts 1.66 s). While moving 19% against 13 to 22% (`moving.txt`).
- **Core amount.** Lava Burst: normal hit 56 to 60k against 73 to 82k, critical 122 to 125k against 155 to 172k (`amounts.txt`; +18, on lower gear,
  is 64k and 128k). The client text of 51505 says its damage is increased by the critical strike chance; the core did that for Elemental only. The missing factor is
  about 1.4. Chain Lightning, Lightning Bolt, Acid Rain and Flame Shock agree within 3 to 7%.
- **Racial.** Our shaman is an orc and no row cast Blood Fury 33697 (`SkillLineAbility` 15035: class mask 576 has the shaman). The +24
  reference casts it 8 times. The damage potion is already drunk as often; the talents equal the +24 reference's.

## Changes

- `264_restoration.dsl`: a block for parties ahead of the heals that fill members up and behind the rows for an endangered member:
  instant Lava Burst (Lava Surge), Flame Shock, Lava Burst into a Flame Shock with 2 s left, Chain Lightning on three or more. All four
  need: every member above 60% and projected at 70% or more, every member but the tank projected at 85% or more, no hit on the whole
  party on its way (`party_hit_ms(25)`), 20% mana. Casts with a cast time let a ready Surging Totem go first.
- Blood Fury at a boss, on a stand or with five creatures near. The Flame Shock and Lava Burst rows behind the heals and the Chain
  Lightning row for five or more are gone; the block covers them. Rows for groups of 10 and more act as before, except that Lava Burst
  hits harder.
- `spell_sha_lava_crit_chance`: the critical strike chance raises Lava Burst's damage for every specialization.
- `2026_12_18_01_characters_bot_rotation_generated.sql` regenerated. One new test case in `tests/game/BotRotationDslFiles.cpp`.

## Before and after, both sides

`paired.txt`: the same fights, losses and 40 seeds with the merged rows and the new rows; one fight is one observation; 95% interval in
brackets. Held out = half of the parties. Trash "200k" is a gather scaled to that loss a second. Damage is without Acid Rain.

| fights | deaths %, all | deaths %, held out | healing k/s, all | damage k/s, all |
|---|---|---|---|---|
| trash as recorded, 633 | 1.3 > 1.4 (+0.1 [-0.1, +0.3]) | 1.0 > 1.2 (+0.2 [+0.0, +0.4]) | -1.6 | 33 > 50 |
| 200k, 92 | 1.0 > 1.1 (+0.1 [-0.2, +0.4]) | 0.4 > 0.7 (+0.3 [-0.1, +0.8]) | -1.4 | 22 > 40 |
| 300k, 93 | 8.4 > 8.1 (-0.3 [-0.9, +0.3]) | 7.3 > 7.6 (+0.3 [-0.5, +1.1]) | -0.9 | 12 > 25 |
| 400k, 92 | 36.4 > 37.0 (+0.6 [-0.4, +1.8]) | 37.6 > 38.3 (+0.7 [-0.6, +2.1]) | -1.3 | 8 > 17 |
| The Hoardmonger, 85 | 4.2 > 4.1 (-0.1 [-1.1, +0.8]) | 5.0 > 4.7 (-0.3 [-1.5, +0.9]) | -1.2 | 9 > 20 |
| The Hoardmonger, losses x 1.15, 85 | 36.3 > 34.1 (-2.2 [-4.4, -0.3]) | 41.6 > 39.0 (-2.6 [-5.9, +0.4]) | -0.8 | 8 > 17 |

No rise in deaths is shown over all fights, but it is not excluded: the four held-out trash rows all lean up by 0.2 to 0.7 points and the interval of the
first one starts at 0. Time with a member under 60% rises by 0.1 to 0.4 points.

**How the variant was chosen.** 38 row sets in four rounds (`variants-round1.txt` to `-round4.txt`; names in `variants.py`, `round4.py`). Rounds
1 to 3 chose on one half of the parties and gave W3 (no 85% condition; +22 k/s in trash, +20 at the boss). Round 4 tried five stricter
conditions **after the held-out half of W3 had been read**, and X5 was taken because it gives up about a fifth of the trash gain and two fifths of the boss gain for the
smallest loss of healing. For that last step the held-out half is therefore not untouched. Between W3 and X5 the replay shows no
difference in deaths outside its noise.

**Rows and core amount apart** (`core.txt`, k/s as recorded trash / boss): merged rows 29 / 7, with the core amount 31 / 9, with the new rows
44 / 17, with both 50 / 20.

## Seconds over a key

`key.txt`: i1903fq's `levels.py`, 400 draws, the party's damage raised by the healer's gain at each number of creatures (`bins.txt`: 2.3%
of the party at one creature, 1.5% at 2 to 4, 0.7% at 5 to 9, 0.3% at ten and more) and by 12 of 810 k/s at the bosses.

| level | median key | whole replayed gain | half of it |
|---|---|---|---|
| +20 | 1689 s | 16 s (7 at the bosses) | 9 s |
| +24 | 2370 s | 24 s (10 at the bosses) | 12 s |

Read the "half" column as the careful one: on single creatures the replay already gives the merged rows 51 k/s where the recorded builds
did 27. The replay's rows are newer than the recorded builds', so part of that is real; how much is unknown.

## What this cannot show

- No server run cast the new rows or Blood Fury, and no log shows the new Lava Burst amount. `rows.check` shows the server loaded them.
- The replay does not move the healer for damage, does not model threat or line of sight, and lets the victim of a gather die every 25 s on average.
- Sentinel of Winter and Nalorakk: no pull of ours is recorded, so the boss gain there is The Hoardmonger's.
- i1903fs's replay evaluated three conditions of the plain damage rows as false, so its healer never attacked. `dsim.py` corrects this and runs the
  "before" again; its figures here differ from i1903fs's.

## What a later combined party run can check

`GD_ARCH` names the archive (path under `$RUNTIME_ROOT/evidence`, then its runs); `GD_ONLY=nw` leaves out the older ones. From the root repo:

    export GD_TMP=/tmp/gd-new GD_ONLY=nw GD_ARCH='nw=<set>/bots-events-final.sqlite.zst:<runs>' PYTHONDONTWRITEBYTECODE=1; mkdir -p $GD_TMP
    uv run -q --with 'click>=8.5,<9' --with rich --with zstandard python <this directory>/load.py
    for t in amounts where need; do python3 <this directory>/$t.py; done

| number | table | recorded builds | expected |
|---|---|---|---|
| Lava Burst critical hit with Flame Shock | `amounts` | 122 to 125k | about 170k; the references have 155 to 172k at +22 to +25 |
| Lava Burst casts a minute at The Hoardmonger | `where` | 0.9 | 2 to 4 |
| healer k/s at The Hoardmonger | `where` | 28 | about 40 |
| damage casts a minute with the lowest member at 80 to 90% | `need` | 0.4 | above 3 |
| first deaths in gathers and at the boss | the run's own death table | that run's base | no rise |

`checks.txt`: build, boot, tests. `sixth-round.check` line 8 fails by design: it looks for a condition of a damage row this set removed;
`rows.check` checks the block in its place. `run.sh` rebuilds the tables.
