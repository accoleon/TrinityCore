# i1903es: why the Restoration Shaman dies in the Den of Nalorakk

Offline: recorded runs only, no party was staged. Base: `slice/i1903ea` at 7c077dcad29 with `slice/i1903en` (2b8c587285f) merged.
The 146 healer deaths of 111 parties are those of i1903dd (87), i1903df (18), i1903dg (37) and i1903dn (4). The task names i1903dj
as the fourth set; its counts add up to 146 only with i1903dn. i1903dj (45 parties, 54 healer deaths) is held out: no number below
was chosen on it. "First" = no party member died since the pull or the encounter opened, "back" = within 15 s after a revival.

## Changes

- `ThreatManager::TauntUpdate` selects the victim at once. Before, a taunt took effect at the creature's next threat update, up to
  1 s later (`THREAT_UPDATE_INTERVAL`).
- `native/264_restoration.dsl`: the row that cast Astral Shift in the first 4 s of every stand is gone; the projection rows stay.
- `native/264_restoration.dsl`: a healing potion at half health or less with a projected loss within 2.5 s of all the health left.
  `_shared/recovery.dsl` keeps its row below 25 percent health.

## Death table and replay (`deaths.txt` has every death)

Each cell: deaths (first/back/later). "Left" = the recorded last 10 s walked again with the logged heals.

| cause | deaths | left, merged hit sizes | + taunt at once, no stand row | + healing potion |
|---|---|---|---|---|
| Feast of Misery | 28 (2/1/25) | 16 (1/0/15) | 15 (1/0/14) | 8 (0/0/8) |
| Ravenous Bellow | 25 (1/0/24) | 2 (0/0/2) | 2 (0/0/2) | 1 (0/0/1) |
| tank dead, its creatures on the healer | 22 (0/2/20) | 22 (0/2/20) | 20 (0/2/18) | 19 (0/2/17) |
| creature melee, tank alive | 22 (12/2/8) | 12 (4/2/6) | 7 (3/2/2) | 5 (2/1/2) |
| Spoiled Supplies | 16 (1/0/15) | 5 (0/0/5) | 4 (0/0/4) | 1 (0/0/1) |
| boss melee, tank alive | 12 (0/0/12) | 8 (0/0/8) | 7 (0/0/7) | 6 (0/0/6) |
| Razor Dive | 11 (1/0/10) | 11 (1/0/10) | 11 (1/0/10) | 8 (0/0/8) |
| Rotten Ground | 5 (2/0/3) | 5 (2/0/3) | 3 (1/0/2) | 0 |
| Earth Bolt | 2 (0/0/2) | 2 (0/0/2) | 2 (0/0/2) | 1 (0/0/1) |
| Toxic Spores, Bonespike Slam, Hearty Bellow | 3 (0/0/3) | 1 | 1 | 1 |
| total | 146 (19/5/122) | 84 (8/4/72) | 72 (6/4/62) | 50 (2/3/45) |

The last column holds only when the healer carries a healing potion. In the recorded runs it carried none (`Items.consumable none`,
`why: empty`), so no potion was drunk before any of the 146 deaths.

60 of the 122 later deaths are in chains at The Hoardmonger where members ran back one by one into a fight still going;
b577684b232 (in the base) holds the corpse until the encounter ends. That is not in the replay.

## Causes of the first deaths

1. **A creature's swing with the tank alive: 12 of 19.** Reference healers at +22 to +25 took no landed creature swing.
   - Taunt late. After 108 of 594 Provokes whose creature swung again within 6 s, the next landed swing hit a member other than
     the tank; in the references' 77 such taunts none did (`taunt.txt`, i1903dj included). 104 of the 105 swings on the same member
     came 8 to 884 ms after the Provoke, evenly spread, one at 1136 ms, which is the threat update's 1 s period; 94 of those creatures
     then swung at the tank. Of 242 creature swings on the healer with the tank alive, 64 landed within 1.1 s after a Provoke on that
     creature entry. The killing swing of first deaths 100, 114, 141 and 146 came 120 to 792 ms after it.
   - Long walks out of a puddle. A 4 yd Rotten Ground sent the healer 30 to 36 yd away through resting packs: deaths 5, 127, 137,
     and an earlier add of 146. Escapes of 20 yd or more woke creatures within 8 s in 43 of 338 cases, those under 12 yd in 55 of
     2188. `slice/i1903en` covers it (`KeepsBand`).
   - The healer 64 to 81 yd from the tank: 108, 118. `slice/i1903en` covers the reach.
   - Insatiable Hunger curse and the tank 112 yd away: 9. `slice/i1903em`.
2. **Party damage without a defensive: 7 of 19** (Feast of Misery 2, Rotten Ground 2, Razor Dive, Ravenous Bellow, Spoiled Supplies).
   Astral Shift was on cooldown at 18 of the 19 first deaths; 10 of its last casts were the stand row's. That row met a median 0.21 of
   maximum health in its 12 s, the projection rows 0.96 and 1.00 (`astral-shift.txt`).

## Which work covers what

| group | covered by | left for the healer's own rows |
|---|---|---|
| Ravenous Bellow, Spoiled Supplies, creature swing sizes | i1903ee hit sizes, i1903eb Avoidance (replayed) | 7 of 41 boss hits before the potion |
| long puddle walks, reach | i1903en (not replayed: positions change) | none |
| Feast of Misery | i1903em Starvation Effigies (not replayed) | potion: 15 to 8 |
| Earth Bolt | i1903eh interrupts (not replayed) | 2 deaths |
| tank dead first | the tank's own work: i1903ei, i1903eq | not a healer cause: 19 of the 50 left |
| run-back chains | b577684b232 (not replayed) | none |

No first death was put down to preparation (i1903ef) or shelter (i1918b); their code was not compared with these deaths.

## Astral Shift gate over whole runs (`replay-net.txt`)

A gate that saves recorded deaths can open others, so every logged Astral Shift was walked again as well. Both rule sets below are
played by the same proxy (perfect knowledge of the next 2.5 s).

| rules | recorded deaths left | new deaths | held out: left of 54 | held out: new |
|---|---|---|---|---|
| stand row kept | 76 | 18 | 14 | 2 |
| no stand row | 72 | 16 | 12 | 2 |
| stand row kept, potion | 53 | 5 | 3 | 0 |
| no stand row, potion | 51 | 4 | 2 | 0 |

The gain from removing the stand row alone is small (6 of 94). The potion is the larger part. Gates at 65 and 80 percent left fewer recorded
deaths (67, 62) but opened 29 and 34 new ones against 16, so the 50 percent gate stays.

## Reference (`reference.txt`, `reference-potions.txt`)

Hits per minute on the healer, median share of maximum health in brackets; Rq8vjW6TXLaMwYPA#1 is the +24.

| | +25 | +24 | +22 | +19 | +18 |
|---|---|---|---|---|---|
| Razor Dive | 1.87 (0.22) | 2.62 (0.20) | 1.69 (0.17) | 2.05 (0.12) | 3.32 (0.14) |
| Feast of Misery | 0.80 (0.22) | 0.73 (0.22) | 0.58 (0.15) | see file | see file |
| Rotten Supplies | 0.74 (0.22) | 0.98 (0.20) | 0.65 (0.18) | see file | 0.54 (0.12) |
| Ravenous Bellow | 0.71 (0.17) | 0.80 (0.12) | 0.84 (0.14) | 0.80 (0.10) | 0.79 (0.11) |
| Hearty Bellow | 1.77 (0.14) | 1.60 (0.13) | 1.27 (0.14) | 1.21 (0.10) | 1.18 (0.11) |
| Spoiled Supplies | 0.35 (0.53) | 0.44 (0.49) | see file | 0.26 (0.32) | 0.36 (0.34) |

- Deaths: none at +18, +19, +24, +25; one at +22 (Primal Echo) and one at +17.
- Astral Shift: 2 to 14 casts a run. +24: at 32 s (37 percent health), 279 (100), 445 (60), 804 (76), 975 (64), 1280, 1430, 1534.
- Concentrated Silvermoon Health Potion: +24 healer at 487 s (27 percent) and 846 s (23), +25 healer at 1535 s (48). Tanks and
  damage dealers drink it too, at 8 to 65 percent.
- Spirit Walk is used to move. No reference healer used Earth Elemental, Stone Bulwark Totem or a healthstone.
- Our rates are in `rates.txt`. They are per minute up to the last fight of runs that mostly end at The Hoardmonger, the
  references' per minute of the whole dungeon, so the two cannot be compared directly.

## What this cannot show

- Whether a run has fewer deaths: a survived hit changes everything after it. The replay ends at the recorded moment of death.
- The projection's real accuracy: the proxy knows the hits that came. The potion is modelled as 547k (the tank's logged heal)
  0.3 s after the hit.
- The taunt change in a fight. It is built and booted, not observed; there is no offline test of `ThreatManager`, which needs live units.
  The change applies to every creature and every taunt on the server.

## Numbers for one later party run

Compare with the values in brackets (i1903dd, df, dg, dn). `S` = the run's event archive.

- Healer deaths per party (146 in 111 = 1.3):
  `sqlite3 S "select count(*) from event e join bot b on b.guid=e.guid where b.class=7 and e.map=2825 and e.subsystem='Combat' and e.feature='death' and e.type='died'"`
- Provokes whose creature swung at a member other than the tank next (108 of 594, i1903dj included): `readers/prov2.py` with `S` linked as a set. Expected: only swings
  within a few ms of the taunt.
- Healing potions drunk by the healer (0): `sqlite3 S "select count(*) from event e join bot b on b.guid=e.guid where b.class=7 and e.subsystem='Items' and e.feature='consumable' and e.type='used' and json_extract(e.payload,'$.category')='heal_potion'"`
- Astral Shift casts that met under 0.3 of maximum health in 12 s (125 of 573): `readers/collect.py`, `ashift.py`, `asm.py`.

The readers read `/tmp/i1903es/<set>.sqlite`, links to the decompressed archives in `RAW-WINDOWS.md`. Checks: `checks.txt`.
