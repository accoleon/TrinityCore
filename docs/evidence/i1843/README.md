# Item 1843 slice i1843: WMO liquid held in another group; the Twin Fangs venom pool is liquid

Cause: `VMAP::WorldModel::GetLocationInfo` returns the group the downward ray hits; `VMapManager::getAreaAndLiquidData`
read liquid only from that group. The Venomous Abyss pool's liquid (LiquidType 1294) is in group 61 while the pit's
floors are group 75, so the core saw none. Upstream TrinityCore (origin/master) and the cores in third-party-cores
have the same single-group lookup; no upstream fix or issue.

Fix: `ModelInstance::FindLiquidGroup` (src/common/Collision/Models/ModelInstance.cpp), called from
`VMapManager::getAreaAndLiquidData` when the hit group has no liquid at the point: the lowest tiled liquid of a group of
the same model whose bound contains the point and whose surface lies above the floor under the point. Deadly Venom
1297338 deals its base points as a share of maximum health (`spell_deadly_venom_liquid`, world migration
2026_12_15_08). Bots: no hazard escape spot and no melee spot in a liquid that hurts the bot (`EscapeSpotUsable`,
`PickMeleeDpsAngle`).

- Liquid before/after at 14 sites (`.bots liquidscan`, scan-sites.sh + sites.txt): liquid-before/ (the unchanged
  lookup), liquid-after/ (final), liquid-after-v1/ (the first version with the upward ceiling test): identical at every
  site of maps 0, 1, 530, 571. Map 3004: venom-pool-3004*.txt, nekzali-room-3004.txt (3 points of the shallow 1293
  venom at x 102-107, the floor in group 31, the liquid in group 30: groups-1293.py).
- Pool test: place.sh (GM `.bots teleport` placements), pool-placements*.txt, pool-ticks*.txt, pool-exits*.txt.
- Pulls: wave1/ (liquid only: Deadly Venom 5-10x the reference), wave2/ (final: 0.33-0.77, no deaths); wave.stage,
  pool.stage, wave2.stage and their -park files. liquid.check: the migration row, the script row, no script errors.
