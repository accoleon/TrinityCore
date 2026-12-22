# i1903fv: the casts of a gather in its projection

Offline: no party was staged. Every number is a projection, or read from archives recorded before these rules (`RAW-WINDOWS.md`).
Merged before the work: `slice/i1903ea` 0fed8995bd5, `slice/i1903fn` fa6274a3b08. Rotation SQL regenerated (54 rows).

## What the projection counted before

No cast. A creature hit the party with its row in `bot_gather_incoming`, a mean per second that does not depend on how many casters live.
The Tender's row held 1.2k a second on the others (the reference's one finished Earth Bolt). Interrupts and stops changed nothing, and Healing
Breeze was not there. Recorded +24 gathers with a Tender against the new projection of the same gather (`compare.txt`):

| most Tenders together | gathers | finished casts a gather, recorded / projected | their damage, recorded | healed, recorded / projected |
|---|---|---|---|---|
| 1 | 258 | 0.90 / 1.02 | 4.5k/s | 2.1M / 2.7M |
| 2 | 58 | 3.12 / 1.89 | 23.0k/s | 6.5M / 4.1M |
| all | 316 | 1.31 / 1.18 | 7.4k/s | 3.0M / 2.9M |

With two Tenders the projection is too low by about 40%: in the archives members were dead or far away. More than three together are not recorded.

## The rule (`BotGatherCasts.h`, `CastClock`)

- `InterruptibleCasts` reads a creature's SmartAI timers for cast bars an interrupt stops: first cast, repeat, cast time, learned damage by who is
  hit, healing as a share of maximum health, control. `PartyCastAnswer` reads the living members' interrupts and stops, cooldowns and what is left of them.
- `Walk` steps the casters with the fight, so the count falls as they die. A kick comes 1.2 s into a cast, and the next cast 5 s after it. A
  cast no interrupt takes gets a stop in its last second; an area stop takes every open one. The fourth control of a category within 18 s does nothing.
- What finishes takes health from the members, gives health back to the creatures, or takes the party's damage and healing (control).
- `Overruns`: more casts than all interrupts and stops take. The damage dealers then strike the casters after a creature whose spike takes a whole
  pool and before the most health (`BotAI::StrikeRank`), in the server and in the projection.
- The rows no longer hold that damage: `NoteIncoming` keeps it apart, migration `2026_12_21_10` clears it from the seed and the learned rows.

| constant | value | from |
|---|---|---|
| `CAST_MISS` | 0.1 finish although an answer was free | archives: 10% (one Tender), 13% (two) |
| `KICK_USED` | 0.8 of the cooldowns | `BotKickPlan::InterruptsShort` |
| `RECAST_SEC` | 5.0 | i1903fn |
| `HEAL_LANDS` | 0.55 of a Breeze | fitted on `compare.txt`: not an independent check |

Four Tenders that do not die finish 21 casts a minute here; i1903fn's simulation, where they die over the last 45%, has 13.5.

## Gathers, before and after (`sizes.txt`, median party, healing 245k)

| key | route pulls 1-9 | 10-12 before | 10-12 now |
|---|---|---|---|
| +15 | 18 in 112 s, unchanged | 17 in 66 s | 17 in 72 s |
| +20 | 17 and 1 in 159 s, now 161 s | 17 in 89 s | 17 in 108 s |
| +24 | 7 and 11 in 199 s, now 201 s | 17 in 122 s | **13 and 4 in 174 s** (17 would take 188 s, one member ends at 60 s) |

## Recorded gathers (`replay.txt`, 245k, allowed of fought)

| | clean | 1-2 deaths | lost |
|---|---|---|---|
| before | 737/755 | 76/92 | 51/91 |
| now | 737/755 | 75/92 | 45/91 |

The seven now refused were six lost gathers and one with deaths, each with one Tender. At 204k and 290k the change is smaller (0 and 1 lost gathers
fewer, 1 clean one refused). None of the 93 gathers with two Tenders changes.

## Seconds to The Hoardmonger (`clock.txt`, +24 with overlap, median and share by 638 s)

| | pulled at | by 638 s |
|---|---|---|
| i1903ea's figure: no casts, the least health struck | 619 | 62% |
| no casts, struck as the server does (most health) | 539 | 92% |
| gathers as before, casts in the fight | 600 | 69% |
| casts counted, most health struck | 609 | 67% |
| **this branch** | **584** | **79%** |

So 619 was not wrong by much, for two errors that cancel: the target order it assumed costs 80 s, the casts it left out 61 s. Without
overlap 676 -> 669 s. At +15 and +20 this branch is 3-4 s slower than before (384 and 460 s), far inside the limit. The simulation has no
death, so the 17-creature gather's projected death at 60 s is not in the "before" row.

## Alternatives at +24 (`alternatives.txt`)

| | pulled at |
|---|---|
| a smaller gather only | 609 |
| never more than two Tenders | 624-626 |
| **casters first while they overrun the party, and the size that follows** (taken) | 584 |
| and the tank's stops on the walk | 582: within the noise, and against the reference Brewmaster, who stops nothing on the walk |
| one interrupt fewer / no stops | 586 / 594 |

Leaving Tenders of route pulls 10-12 for later: with one left a member still ends at 42 s; with two left the 15 take 108 s and all live, plus 30 s for
each one alone. The server cannot leave them: a pack within the assistance radius comes as a whole.

## The references (`references.txt`)

All 16 gathers of five creatures or more before The Hoardmonger, in the five references (+21 to +25), stay allowed with their own interrupts and
stops. The rule refuses none; it adds 0 to 10 s. Reach, own healing, damage and the 365k healing are those of 26582959 for all five.

## For the merge

- `BotGatherProjection.h`: `Target` has `MaxHealth` and `Casts` at its end, `Fight::Answer`, `SimResult::Casts`; `Walk` steps the clock and passes it to
  `members`; `StruckBefore` has a fourth argument; two lines in `Step`.
- `BotGatherCapacity.cpp`: `MakeTarget` takes the tank and the members (six calls); `ProjectFight` sets `Answer`; `ProjectBeside` one loop; `NoteIncoming`, `Tally`,
  `Sample` and `Learn` keep the casts apart; three fields in the `decide` row. `BotGatherCapacity.h`: `MemberAcc::Casts`, `NoteIncoming`'s argument.
- New code in `BotGatherCasts.h`, `BotRotationMgrKick.cpp`, `BotAIAssist.cpp`; `BotKickBoard::Overrun`.
- No guide change, no new `Bot.*` key.

## What it cannot show

- Only the Tender's casts are compared with records. Frigid Mauler 241872 and Stormbound Mystic 245139 go through the same rule unchecked. Channels and casts of boss
  scripts are not counted, and neither is damage over time.
- Line of sight and reach are only in `CAST_MISS`. A cast counts as its mean over the members, so two Earth Bolts on one member in a second are not seen.
- A stop's cooldown is the spell's own; talents that shorten it are not read.
- The capacity and the target order have not run in a server fight.

## Numbers for one party run

| number | now | expected |
|---|---|---|
| route pulls 10-12 at +24, `chosen` in `decide` | 17 | 13, then 4 |
| `casts_finished` of `decide` against the finished casts of that gather | - | within a third |
| finished Earth Bolts a minute with two Tenders | 2.5 | lower |
| `casters_overrun` with `overrun` true, and the Tenders' death order in it | - | only with three or more; Tenders before Gatherers |
| The Hoardmonger pulled | - | near 584 s |

    sqlite3 -readonly <archive> "SELECT run_id, t, json_extract(payload,'$.chosen'), json_extract(payload,'$.route_pulls'), json_extract(payload,'$.casts_begun'), json_extract(payload,'$.casts_finished') FROM event WHERE feature='pull' AND type='capacity' AND json_extract(payload,'$.result')='decide'"
    sqlite3 -readonly <archive> "SELECT run_id, t, payload FROM event WHERE feature='controller' AND type='casters_overrun'"
    cd docs/evidence/i1903fn && uv run -q --no-project --with 'click>=8.5,<9' python3 -B casts.py && python3 -B table.py      # its archive added to SETS

## Reproduce

`../i1903fi/build.sh`, `../i1903fi/extract.py` and `../i1903fn/casts.py` write `/tmp/fi` and `/tmp/fn`; then here, with the same `uv run` line, `compare.py`,
`cast_sizes.py`, `cast_replay.py`, `cast_clock.py`, `alternatives.py`, `references.py`.
