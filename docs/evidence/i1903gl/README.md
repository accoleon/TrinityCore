# i1903gl: spell bursts on a party standing in one place, Den of Nalorakk before The Hoardmonger

Offline: no party was staged, and the two new spell scripts have compiled and booted but no Gatherer has cast with them yet. Ours: party run 1 (six parties at +24, six at +20). Logs: eight stored runs, +18 to +25,
only one of them at +24. "Saved" = the member lives through the recorded second of its death in `replay.py`; nothing after that second is known.

## Result

- **Rotten Ground 1297701 was wrong on the server.** `../i1903gk` listed it under Rotten Supplies. A member in several pools took a tick of each: 2-4 pools at once in 83 of 356 ticks, in the logs 0 of 110. The pool also opened at the hit; in the logs 1.01-1.11 s after it.
- **Rotten Supplies 1297699 bunched on members.** Two Gatherers within 0.1 s hit the same member in 51% of pairs, logs 12%: ours drew from the threat list, which holds only some members.
- With one pool at a time ours take 0.41 ticks a throw, the logs 0.38 (`classes.txt`).
- Hit sizes, casts per creature and minute, bleed and Feast of Misery need no change.

## Server values (`values.txt`, `net.txt`, `sync.txt`, `rule_fit.txt`, `ground.txt`, `ground_ref.txt`, `radius.txt`)

| | logs | ours before | now |
|---|---|---|---|
| Rotten Supplies, first after contact, s (10/50/90%) | 5.5 / 8.5 / 10.1 | 8.3 / 10.7 / 13.4 (+24) | timer 5.0-9.5 |
| repeat, s; casts a Gatherer-minute | 17-18.2; 3.45 | 17.1-18.2; 3.19 | same |
| weight of a member another Gatherer hit within 15 s; of the own previous victim | 0.13; 2.0 | about 1.6; 1.0 | 0.13; 2.0 |
| pool opens after the hit; reach | 1.0 s; 4 yd | 0 s; 4 yd | 1.0 s; 4 yd |
| pools ticking on one member | 1 | up to 4 | 1 (`spell_group` 1297701, exclusive) |
| Razor Dive: gap, casts a Striker-minute, on the tank | 21.9 s, 2.69, 0 | 22.2 s, 2.69, 2% | not changed |
| Feast: first tick, ticks a Spirit-minute | 10.7 s, 2.25 | 10.5 s, 2.39 | not changed |
| Earth Bolt hits a Tender-minute | 0.91 (21 hits) | 1.43 | interrupts, `../i1903fn` |

The pick weights are the best of ten tried (chi-square 14.5 over 9 figures); the logs' rounds of three hits have fewer all-different rounds (25%) than the rule gives (53%).

Most damage on one member in a 10 s sample, k at +24 size, 10-14 casters alive (`windows.txt`), median / 75th / 90th. The 97th and worst of ours hold ticks on immune members and are not used.

| | 1 s | 2 s | 3 s |
|---|---|---|---|
| logs | 927 / 1237 / 1547 | 1238 / 1776 / 2064 | 1738 / 2085 / 2683 |
| ours +24 | 1158 / 1508 / 2166 | 1467 / 1856 / 2476 | 1738 / 2165 / 2783 |

## Replay of the 28 first deaths (`replay.txt`, `levers.txt`)

| | saved |
|---|---|
| one pool at a time | 6 |
| and the pool 1 s later, members reacting as before | 4: two of those ticks only come later |
| and the member gone when its pool opens (announced at the hit) | 7: tb197 tc434 tf523 ub201 uc85 ud85 ue75 |
| Rotten Supplies drawn again: old weights / new weights | 6.3 saved, 6.0 new deaths / 5.5 saved, 4.2 new deaths |

A redraw also moves hits onto members that had no shield or defensive for them, so both rows count deaths too high; compare them only with each other.

The announcement is the bot side: the script calls `BotHazard::NotePendingImpact` at the hit. It has no value to tune, so there was nothing to fit on half of the stands.

## How the references live through the same windows (`survive.txt`, `saves.txt`, `regained.txt`, `selfheal.txt`)

Windows of 3 s with 1200k and more, 7+ creatures, means in maximum health: logs +23 to +25 (45 windows) / ours +24 (124).

| raw | reductions | shields | regained | lowest | a defensive pressed |
|---|---|---|---|---|---|
| 1.43 / 1.51 | 0.43 / 0.52 | 0.22 / 0.13 | 0.49 / 0.36 | 0.54 / 0.38 | 58% / 74% |

- Defensives are not the gap: ours press more and take off more. Position is not either: 2-3 members within 8 yd on both sides, and a spread member lives no better.
- Stops take nothing measurable away: casts per caster-minute are equal, Earth Bolt apart.
- Shields: Soulcoil Barrier 165k a window in the +24 log (13 windows), 79k in ours. Not followed up.
- Fueled by Violence heals 1129k a minute there and 186k in ours, but ours overheals (57M raw in 35 minutes): no fault (`violence.txt`).
- The windows of ours that end under 20% health hold 1.5 Rotten Ground ticks, the others 0.2 (`spirit.txt`).

No second rule was built. The ready defensives the deaths leave would reach two or three of them, too few to fit and judge on halves.

## Spirit of Hunger 245855 in the gather projection (`feast.txt`, `feast_line.txt`)

The spell is right, the rule is wrong. Raw tick by key +18 to +25, k: 175, 192, 211, 233, 256, 281, 309, 340; five ticks in 4 s, the first 10-11 s after contact, in the logs and in ours.
`SpikeLine` asks a member to hold `other_spike` (1337k) less average healing at one moment, 5 s before the first tick. 1337k is the worst member's whole Feast, more than any pool (about 1050k), so somebody ends whenever the Spirit arrives.
Health really needed at the start of a Feast, 7+ creatures, 10/50/90%: logs +23 to +25 313 / 388 / 725k, ours +24 255 / 505 / 896k. Shields (196k / 50k) are not in the rule, and 640k / 606k are regained during the Feast.
That no member died within 10 s of the Spirit joining proves nothing: its first tick comes later. Of 304 Feasts on a member at +24, 5 ended in a death.

## Gather size at +24 (`sizes.txt`)

| creatures | gathers | first deaths recorded | after the server fix | and the pool announced |
|---|---|---|---|---|
| 1-6 | 57 | 4 | 4 | 4 |
| 7-10 | 3 | 3 | 3 | 3 |
| 11-14 | 2 | 2 | 2 | 2 |
| 15+ | 4 | 5 | 4 | 1 |

One of the 15 first deaths at +24 lies outside these gathers. **No size can be called survivable from this**: nine gathers of 7 and more, and the replay ends at the recorded death. Largest cause left: swings on damage dealers (without any swing 13 more are saved, i1903gm). Of the spells, Earth Bolt, Feast and Razor Dive would each save 6 more if gone.
uf772 died of Razor Dive after its party had gone into wipe recovery, which ends the rotation while the bleed still ticks (i1903gf's subject).

## Checks

`boot-check.txt`: 9 of 9, with `Bot.Dungeon.WalkOnLeftoverSeconds = 4` and `Bot.Dungeon.OverlapPullYards = 80` in the slice's `bots.conf` (the base reads them). `bot-state-teardown.py --ref slice/i1903gl`: 0 findings. No telemetry schema file is touched. Offline tests 747,699 assertions in 563 cases, new `tests/game/RottenSuppliesTarget.cpp`. `wow-sql-migration check` ok.
The Validate line gone since `../i1903fs/rows.check` (53 to 52): `235450`, `spell_mage_prismatic_barrier`; the wave's own log has 52 too.

## Reproduce

`../i1903gk/extract.py DB 50` (writes `/tmp/gk`), `extract_ref.py` (writes `/tmp/gl`), then each `X.py` for `X.txt`; `replay.py 100`.
