# The Hoardmonger at +20: what a bellow leaves of the Arcane Mage
Before: the sets i1903pd (ten keys) and i1903pg (eleven). Wave of this set: 28e435855a6f, twelve parties, `set.stage`.
Built on slice/i1903pr (its text of the value rule and the timeline), merged in 53392a87ec3.

| cause | proof | state |
|---|---|---|
| an emptied absorb aura stands on: amounts are doubles, the part taken off is a whole number, a fraction stays and `GetAmount() <= 0` never holds | `before-emptied-absorbs`: Prismatic Barrier 235450 emptied 213 times, 211 stood on, 47 s on average; the row, the guard plan and the value rule all wait for it to go. Two of the three deaths (pd key 5 at 514.2 s, pg key 2 at 495.1 s) had such an aura and no barrier | fixed in the core (`AuraEffect::IsAbsorbSpent`) |
| Alter Time 342245 pressed by the burst plan's clock, never pressed again to take the health back | pd 9 presses, 0 returns; logged Mages press it before 6 of 12 bellows and again 0.4 to 1.0 s after (`logs-mage-defensives`) | an order of the controller (`BotDefensiveValue::KeepsHealth`, `TakesHealthBack`) |
| pg key 4 at 521.1 s: the Mage enters the bellow at 36 percent, after two undispelled Toxic Spores and a healer who walked and healed others | `before-pg-bellow` | open |

The timeline knew the hit and its ticks before it landed (89 percent ahead at 4.1 s, 130 at 1.1 s), and the value rule counts them as one: it had no defensive it held to be ready.

Tables: `logs-*` (each member's bellows, casts, health), `before-*` (ours), `bellow-by-specialization`, `mirror-image-row` (how often the row of i1903pe would press),
`verdict` (the wave), `emptied-absorbs` (the wave), `unit-tests`, `tidy-and-sql`. Readers in `readers/`; they read an unpacked archive, `/tmp/px/<set>/ev.sqlite`.

## The wave
Started after the last pull before the boss (`pulls_done` 10, 10, 13 for 23320902, 24460440, 23351536) with the cooldowns the logged players have left there. The offerings were not staged (`used`): each party used them and
fought the spirits itself, and met the boss 173 to 364 s into its clock.

| check | result |
|---|---|
| no death at the boss in 11 of 12 keys | 12 of 12 |
| no member under 20 percent after a Hearty Bellow | 1 of 210: key 8, Demonology Warlock, 13 percent at 408 s. After a Ravenous Bellow 1234681: 2 of 160, 2 and 15 percent, key 8 |
| lowest tenth of health before a wave of Spoiled Supplies, at least 90 | 98 (92 to 100 by key); by the same rule pd 93, pg 96 |
| boss's time within 1.25 of the log's | 0.88 to 1.21 |

Emptied Prismatic Barriers still up after 1.5 s: 0 of 166 (before 211 of 213).

## Open
- An accepted defensive order is closed by the cast of any other own defensive (`BotDefensivePlan::Lane::Fire` takes the bot's first unfired order whatever its spell). Key 8 at 399.48 s: Unending Resolve 104773 was due at
  398.66 s for a hit projected to leave -63 percent, Dark Pact 108416 closed the order, Unending Resolve came at 404.22 s, 4 s after the hit. `orders-closed-by-another`: 6 orders here, 7 in pd, 4 in pg, all on hits projected to kill. Not changed: found after the wave.
- Key 8, Ravenous Bellow at 360.0 s: Unending Resolve 14 s and Dark Pact 33 s from ready, the absorb worn down by undispelled Toxic Spores.
- Two presses of Alter Time (keys 6 and 7) were not taken back though the Mage stood at 27 and 28 percent. Either the check of the place or the wait for a heavy hit kept it; no row says which.
- Mirror Image (`mirror-image-row`): 153 presses over 11 keys, one in 2.4 minutes; it would stand over 4 of 41 Hearty Bellows and be ready but not up at 9.
