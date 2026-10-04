# Evidence - roadmap item 234: LFG entrances for raid maps 2481 + 2549

Slice `raidentrances234`, 2026-10-03. Migration
`sql/updates/world/master/2026_10_03_05_world_raid_entrances_unresolved.sql`
(applied hash `1277D04AB61C24065CE3F62D0899A363442245AB`).

| shot | what it shows |
|---|---|
| `2481-arrival.png` | in-world, minimap `Sepulcher of the First Ones`, just after `.go xyz -3830 -1689 140 2481` |
| `2481-gps.png` / `2481-gps-crop.jpg` | `.gps` at the authored point: `Map: 2481 (Sepulcher of the First Ones) Zone: 13742`, `X: -3830.00 Y: -1689.00 Z: 139.548981 GroundZ: 139.548981`, `MMap: 1` |
| `2549-gps.png` / `2549-gps-crop.jpg` | `.gps` at the authored point: `Map: 2549 (Amirdrassil, the Dream's Hope) Zone: 14643`, `X: 3069.00 Y: 13116.00 Z: 349.248962 GroundZ: 349.248962`, `MMap: 1` |

Server-side corroboration (`characters` row for Amelia, after `saveall`):

    map   position_x  position_y  position_z  orientation  zone
    2481  -3830       -1689       139.548     0            13742
    2549  3069        13116       349.29      0            14643

The authored `z` (140 / 350) settles onto the floor within 0.45 / 0.75 yd, so no correction was
needed. The harness overlay (`PROPOSAL ...`) in `2481-gps.png` is the WowTestHarness debug text and
does not obscure the `.gps` lines.
