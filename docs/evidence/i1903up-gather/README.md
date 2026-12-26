# The second gather's lost seconds and the patrol beside it: a pacing creature left behind, and a lead through the patrol's walk

One wave of 14 parties on `ff5359a6c33` (`set.stage`, `mplus-run play --until 420`): 9 of route 23351536 at +20, 5 of `blood` at +21. **Result: fail.**
Two later corrections (head `11fddf52525`) have been seen in 4 parties only (`case2.stage`), staged by hand on a server that had played keys before. They were **not measured by a wave**.

| check | wanted | wave on ff5359a6c33 | |
|---|---|---|---|
| second gather of 23351536, median | <= 155 s | 164 (135 to 336); i1903tz 150, i1903uk 196 | **fail** |
| second gather of `blood` cleared, median | <= 172 s | 177 (160 to 184) by the rule of i1903ub's `gate.py`; by the same rule i1903uk 184 in 3 keys, i1903tz 175 in 2 | **fail** |
| patrol 11000565 joins | <= 1 of 14 | 3 (ra for 3 s, rb, rg), all on 23351536 | **fail** |
| wipes | 0 | 1 (rg, 179 s) | **fail** |
| keys without a death | >= 13 of 14 | 10 (rb 1, rc 1, rf 5, rg 5 deaths) | **fail** |

## Where the 46 seconds between i1903tz and i1903uk lie

`tables/split-tz.txt`, `split-uk.txt` (first entry to the next pull's first entry; medians 143 and 190):

- **Both builds have two kinds of key.** In the quick ones all twelve creatures are in after 14 to 25 s and the gather takes 127 to 166 s. In the slow ones Thornclaw Gatherer 11000603 comes alone 68 to 144 s after the first.
  Slow by the row `skip` / `no_join`: 4 of 9 in i1903tz (ze, zf, zg, zi), 2 of 7 in i1903uk (ua, ue). A slow key takes 143 to 225 s in the first and 164 and 190 in the second.
- **The rest of i1903uk's excess**: uc and ud had the patrol (deaths, recovery; 226 and 271 s), uf drew the pack behind the Gatherer with its taunt and fought 15 creatures, ug met that pack at 238 s.
- **Damage a second is the same** in keys of one kind: quick 1.7 to 2.1 M in i1903tz, 2.1 (ub) and 2.4 (uf, 15 creatures) in i1903uk; slow 1.3 to 1.8 and 1.4. The seconds after the last kill are the same (46 and 51).
- **No rule that is only in i1903uk is shown to cost time.** `back` rows are more frequent there (46 in 7 keys, 18 in 9), and 26 of them are in ua alone. ub, without them, is as quick as i1903tz's quick keys. With 7 keys this rules
  out no small cost. The two medians come from a mixture of two kinds of key, so they jump with one or two keys.

**The change that costs the time is live since 2a0d5c21a05** (22 December, "a far draw without sight"): the puller leaves a creature it cannot draw from a far place after 2.5 s. The rule has its use where the creature has no sight.
But 11000603 paces 8 yd (path 24181304, 4 to 5 s at each end). The tank stops 28 yd from where it was, the creature is 35 to 36 yd away on arrival, Growl reaches 30.6, and after 2.5 s the leg is dropped. All eight skips of the two sets
(route 24460440 included: zk, uh) stood 34.9 to 36.5 yd off.

The two builds were not played against each other again: `mplus-run` refuses a slice that has played keys, and its remedy removes the slice. Both slices were started for ten minutes, staged nothing, and are back on their branches.

## The patrol: where the tank leads

`tables/lead-before.txt`, least yards from the tank to the patrol's walk between the Keen-Eyed Strikers and the stand:

- **Logs of +19 and more that come this way: 11 to 20 yd in 8 of 8** (23351536 itself 18), 0 to 3 s under 16.5 yd.
- i1903uk 0 to 4 yd in 7 of 7, 6 to 10 s under 16.5. i1903tz 0 to 7 yd in 6 of 9.

The tank walks along the walk itself; its creatures and members trail 20 to 40 yd behind it. That is where uc (a tick on a trailing Striker), ud (Acid Rain on the trail) and un (the healer) woke the patrol.
`patrol_round` looks only at the tank's own meeting with the patrol, not at what follows it.

## Changed

1. **A creature that walked out of the taunt is gone after** by a new way; where none leads there it is waited for 12 s instead of 2.5 (`BotPullApproach::WalkedOff`, `AtDrawMs`, `GoesAfter`; row `chain` / `walked_off`).
   One that stands in reach without sight is still left after 2.5 s.
2. **A gather's way stays off the whole walk of a patrol** that is no part of the pull, if it is at most 20 yd longer (`KeepsOffWalk`, `RoundWalks`; row `patrol_walk`). Not on the way with a pack to its boss.
3. After the wave: **the pack whose way stays off the walk is drawn before the one behind it** (`OffWalkFirst`, row `off_walk_first`), what is already drawn closes no way beside the walk, and the wait of 1. went from 8 to 12 s.

## What the wave showed

- **No key of the nine dropped the Gatherer** (6 of 16 on this route before; Fisher's exact test, two-sided, p = 0.06). The last creature came 20 to 43 s after the first, but for rg, which wiped.
- **The way off the walk held only on the first leg.** On the second leg `patrol_walk` answered `none`: the Gatherer behind the walk came before the pack at the stand, or the drawn Curious Yearlings lay on the strip beside the walk. The tank still
  crossed at 0 to 4 yd in 8 of 9 keys (`tables/lead-wave1.txt`). This is why 3. was written.
- `blood`: no join and no death in 5 keys, though its tank still crossed at 0 to 15 yd. By the creatures' own ends, stragglers included, its gather was cleared at 194 s against i1903uk's 197 (`tables/blood-cleared.txt`).
- Joins (`tables/joins-wave1.txt`): rb noticed the tank at 16.4 yd on a way round by the north; rg the healer, who stood and healed on the walk (15.1 yd). ra noticed an Arcane Phoenix called where the mage had been put back to (54, -37 from
  4100, -5100) in mid-fight; Alter Time is the likely reason, not proved.

## The two cases after it (not a wave)

- `case.stage` on ac9f06790fc: 3 of 23351536, 1 of `blood`. No join, no death. The leg swap never came: the stand's own pack was left out of it. sb took the new way (16 yd); it gave the Gatherer up after 8 s, 1.3 s after it had turned back.
- `case2.stage` on 11fddf52525, the head: **the tank kept 19, 19 and 17 yd from the walk on 23351536** (log 18) and 16 on `blood`. The gather took 138 (ta) and 135 s (tc). A Mirror Image woke the patrol for 0 s in ta (16.45 of 16.5 yd).
  tb wiped and tc lost two members **in the first gather**; neither had a row of the new rules before those deaths. rf of the wave began the same way: its healer died at 98.8 s to a bleed that ran from 89 s.
  Whether the first gather kills more often than before is **open**: i1903tz had no death in 14 keys, this wave 4 keys with deaths (p = 0.10), i1903uk 3.

## Deaths of the wave (`tables/deaths-wave1.txt`)

"Ready" is what the row lists: every own defensive was still on cooldown, and no external was listed. Nothing stood ready.

| key | second | member | killer | shortest cooldown left |
|---|---|---|---|---|
| rf | 98.8 | Restoration Shaman | Keen-Eyed Striker, Razor Dive 1238439 | Astral Shift 36 s |
| rf | 109.8 | Arcane Mage | Keen-Eyed Striker, 1238439 | 235450 22 s |
| rf | 118.1 | Arms Warrior | Keen-Eyed Striker, 1238439 | Die by the Sword 31 s |
| rf | 157.8 | Subtlety Rogue | Spirit of Hunger, 1238725 | Evasion 6 s |
| rf | 239.3 | Restoration Shaman | Keen-Eyed Striker, 1238439 | Astral Shift 5 s |
| rg | 128.6 | Subtlety Rogue | Keen-Eyed Striker, 1238439 | Feint 3 s |
| rg | 151.6 | Arcane Mage | Spirit of Hunger, 1238725 | 235450 12 s |
| rg | 151.6 | Restoration Shaman | Spirit of Hunger, 1238725 | Astral Shift 65 s |
| rg | 164.7 | Arms Warrior | Earthwhisper Tender, Earth Bolt 1241214 | Die by the Sword 79 s |
| rg | 179.4 | Guardian Druid | Earthwhisper Tender, 1241214 | Barkskin 22812 6 s |
| rb | 190.3 | Arcane Mage | Spirit of Hunger, 1238725 | 55342 7 s |
| rc | 281.2 | Arms Warrior | Thornclaw Gatherer, 1297701 | Die by the Sword 100 s |

## World update and gates

**The server was starved for three of the wave's eight minutes**, so its times and deaths are not a clean measure of the build. `tables/world-tick.txt`, whole calls of the world update from the staging on, windows of 60 to 65 s:

| window (PST) | second of the keys, about | updates | p50 | p95 | max |
|---|---|---|---|---|---|
| to 07:30:35 | to 38 | 28410 | 0.06 ms | 8 ms | 125 ms |
| to 07:31:40 | 38 to 103 | **1718** | 33 ms | 131 ms | 354 ms |
| to 07:34:51 (three windows) | 103 to 294 | 22112 to 29942 | 0.06 to 0.13 ms | 8 to 16 ms | 92 ms |
| to 07:35:55 | 294 to 358 | **2273** | 33 ms | 131 ms | 404 ms |
| to 07:37:00 | 358 to 423 | **2625** | 16 ms | 66 ms | 536 ms |

i1903uk's lowest window had 19012 updates, i1903tz's 10582. The console's own reading, one sample in six seconds (78, `wave/tick.txt` of the archive), gives median 2, p95 136, max 206 ms and misses the peaks.
In the slow windows every timer costs 2 to 4 times as much a call, trivial ones too (`rotation_guard_match` 4.1 us against 1.5 to 2.0), and the path searches take no more time in all (`tables/perf-per-call.txt`). That points to the host's CPU being
taken by something else, not to the new way search; **what took it was not found**. This slice ran no build or test then. The first gather's deaths of rf (98.8 s) fall in the first slow window; whether the lag caused them is open.

Unit tests of the head in a fresh directory: `tables/tests.txt`. Tidy gate: `tables/tidy.txt`. SQL check: `tables/sql-check.txt`. The branch changes no SQL.
