# item 1814: raid finder The Soulcoilers trash packs linked and cleared before Nek'zali

Stage: `docs/reference/wcl/3470-raid-finder-nekzali.stage` (`finder 3316`, from the entrance), five raid copies per
wave (`--suffix`), staged back to back; the previous wave's bots parked first (`park-*.stage`). Stockade:
`stockade.stage` (one party, `finder 12`), five copies per side.

| set | build | raids |
|---|---|---|
| `before.txt` | bots tip 69d93958e0 sources (fix commit's Bots sources checked out over it) | a, g-k (6; a was staged at slice creation, rebuilt and re-staged at boot) |
| `after1.txt` | 9a2db48f2d + 1c740f6e38: boss-room clear + `creature_formations` | l-p |
| `after2.txt` | 8e02afb9dc: + the caster-following area's walk in the area-open test, `engaged by` log | q-u |
| `after3.txt` | 398c869bfa: + `Group.pull.engaged` row | v-z |
| `after4.txt` | f1be1a7e15 (binary built from the same sources before the commit, banner 44940710dd92+): + the bot totem guard | za-ze |
| `stockade-before.txt` / `stockade-after.txt` | tip / 8e02afb9dc | Stk* a-e / f-j |

`summary.txt`: per set kill median/range/IQR/stdev, deaths, wipes, raids with pre-boss trash alive at the encounter
open, worst pack aggro spread, the four-pack's fight length. `after4.check`: `observe i1814 check --since-boot`.

Aggro spread source: `(engaged)` = `Group.pull.engaged` rows (the tick each creature first attacks a member, after-3
on); `(combat)` = the first combat event of the raid's bots naming the creature (damage done or taken, an engage
row), a lagging proxy used where the build has no engaged row.

Findings:
- Four-pack (99401736-39): before, 4.6-31.9 s from first to last member in combat, two of six raids with a Juggernaut
  alive when Nek'zali opened; the pull committed 3 of 4 (`pack_spawns` without 99401738). With the formation the
  boss-room pick commits all four (`picker boss_room`, `clear_first` rows) and they engage in one tick.
- The encounter opened during or at the end of the trash fight from three bot-side causes, each traced and closed:
  Mellezel's Starfall 191034 cast at x 140 (65 yd from Nek'zali) then walked with to x 152-156 (after-1 m, o, p);
  a Searing Totem 2523 at 45.5 yd (after-2 s, `engaged by Searing Totem`); the boss walk reaching her while a
  Juggernaut stood unlinked (before).
- after-3 + after-4: 0/10 raids with trash alive at the open, every pack in one tick, kill median 141.9 s (before
  151.6 s), 0 deaths, 0 wipes. Kill-time range 12.2 s against 5.2 s before (IQR 4.7 vs 4.8): the slow pull (y,
  151.1 s) is Intermission 67.5 s and Stage Two 43.9 s, not trash (Stage One 39.7 s).
- Stockade: 5/5 finished, 3/3 bosses, 0 deaths, 0 wipes on both sides (782-1010 s before, 819-908 s after); after,
  one or two `boss_room` picks per run: Rumbling Earth by Lord Overheat, the Riverpaw Shaman pack by Hogger.
