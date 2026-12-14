# item 1777a: target planner on the instance controller (raid finder Nek'zali 3470)

Stage: `docs/reference/wcl/3470-raid-finder-nekzali.stage` (the default reference YrXcwT3CxzbGtPQg#1's players), five
concurrent raid copies per side (`--suffix`), fresh bots each wave.

## Rebased base (bots tip e0744adb08, upstream 12.1.7 data)

| set | build | encounters | what |
|---|---|---|---|
| `before/` | e0744adb08 (bots tip) | 25-29 | before side |
| `after-split/` | 00b638652f | 30-34 | Target orders, add split only (no strategy) |
| `after-auto-v1/` | 5087688420 | 35-39 | strategy v1 (energy at kill + healing + burst gates): chose the split throughout |
| `after-auto-v2/` | e285fc7b49 | 40-44 | strategy v2 (kill to the energy reset vs time to Uncoiled Rage; healing/burst reported only) |
| `after-boss/` | e285fc7b49, boss-through forced by the former config key | 45, 48-51 | boss-through forced: the projection's check |
| `after-auto-v3/` | 6bf7c588f5 | 60, 62-65 | health curve gate, hysteresis, Focus for tanks and healers; ~1430 bots online |
| `after-boss-v3/` | 6bf7c588f5, `.bots controller strategy boss <instance>` | 59, 61, 66-68 | forced boss-through (59 and 61 forced only from 110 s / mid-pull: the command reached them late) |
| `after-twinfangs/` | 6bf7c588f5 | 69-71 | The Twin Fangs 3421 stage, same wave as v3 |
| `before-loaded/`, `before-twinfangs/` | e0744adb08 | 81-85, 86-88 | before side with ~1650 bots online (old waves still logged in): load-confounded, kept as history |
| `after-clean/`, `after-clean-twinfangs/` | 92bbf339de (code of 6bf7c588f5) | 94-98, 99-101 | clean pair: every earlier bot parked, 8 raids online |
| `before-clean/`, `before-clean-twinfangs/` | e0744adb08 | 105-109, 110-112 | clean pair, before side (suffix `ef` for the fifth raid: `ee` did not start twice) |

The acceptance compares `after-clean` with `before-clean` (same population, same stage, back to back).

- `curve.py` / `curve-v3.txt` / `curve-clean.txt`: projected (`Group.controller.target_projection`) against measured
  (`Combat.damage.taken`) peak raid damage a second (5 s window) and lowest mean / lowest member health per pull.
- `intermission.py` / `intermission.txt`: Ritual to Stage Two, Echo of Jawae lifetimes and spans, Venomfang Juggernaut damage.
- `orders-v3.txt`, `orders-clean.txt`: the Target order counts of those waves (`orders.sql`).
- `policies-priority.txt`: the encounter policies with priority adds (Focus orders on an add); the other policies get
  Focus orders on the boss.

- `costs.txt` (`summarize.py`): per pull kill time, deaths, Soulcoil Rite count (the `rite` notes), Restless Amani units and
  alive at the kill, damage taken from Soulcoil Rite 1288772, Corpse Blight 1294729 and its damage over time 1307939,
  Uncoiled Rage 1284034, and the Echo of Jawae median lifetime.
- `orders.sql` / `orders.txt`: every Target order (`Group.controller.order kind=target`) acknowledged and closed, per wave.
- `strategy-changes-auto-v2.txt`: every strategy change row (`Group.controller.target_strategy changed=1`) of the v2 wave.
- `prior-per-spec.txt`: the rate prior (median damage per player per spec over `before/`).
- `unit-tests.txt`: `[bottarget]`, `[botsoak]` and the whole suite on the rebased tree.
- Raw windows: `RAW-WINDOWS.md`.

## Old base (history; bots tip before the 12.1.7 rebase)

`before-oldbase/` (encounters 1-5), `after-1-oldbase/` (10-14: first planner, Restless Amani read 0 s to the well while
stunned and took five dealers each), `after-2-oldbase/` (15-19: walking pace ETA). Measured against the old base; the
numbers do not carry over to the rebased base.
