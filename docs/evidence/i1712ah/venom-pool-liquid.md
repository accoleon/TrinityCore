# The Twin Fangs venom pool: liquid in retail vs our data

## Retail (client DB2)
- `wowdb2 get LiquidType --id 1294`: `12FX - Ula'Tek - (RAID) Interior - Deep - JWA`, textures `12_venom\12fx_venom_*`,
  Flags 120, **SpellID 1315732**.
- `wowdb2 get SpellName --id 1315732`: Deadly Venom. SpellEffect 1348175: aura 23 (periodic trigger), period 1000 ms,
  trigger 1297338 (Deadly Venom: "The venom inflicts $s1 Nature damage every $t1 sec while players are within it").
- So the pool is liquid of type 1294 and the liquid itself applies Deadly Venom (the client and TrinityCore's
  `Player::UpdateZone`/liquid status cast a LiquidType's SpellID on a unit in it). A player who falls in swims in it.

## Our data (data/maps, data/vmaps, data/mmaps for map 3004)
- ADT liquid (`data/maps/3004_*.map`): only tiles 28_31, 28_32, 29_31, 29_32 carry liquid 1294, at heights up to 387.15
  (not this room). The pit's tiles carry none. Reader: `mapliq.py`.
- WMO liquid (`data/vmaps`): the raid's WMO `FILE006F31BB.xxx` is placed at (0, 0, 500), rotation 0, on map 3004
  (vmtile spawn). Its group 61 (mogp 0x83003a05, bound z 410.5-951.8, x 402-865, y -266-333) holds a 71 x 81 tile
  liquid of type 1294 at world z **466.22** over x 483-779, y -171-166 - the whole pit (flags 0x40; 0x0F = none on 1617
  edge tiles). The extraction has the pool.
- The navmesh has it too: polygons of area 8 (magma/slime) at z 466.4 cover the pool and join the platform's component
  (the "surface-twin FOLLOWABLE" route); the bed (z 444.8) under them is its own component.
- Group 61 has triangles, but none under the pool: the pool's floors (bed z 444.8, platform z 468.4) are group 75
  (no liquid). Readers: `vmoliq.py`, `vmtree.py`, `groups.py`; the pit map `ascii.py`; the links `links.py` -> `swim-links.json`.

## Cause
`VMAP::WorldModel::GetLocationInfo` (src/common/Collision/Models/WorldModel.cpp:537) casts a ray down and keeps the
nearest group whose triangles it hits (`GroupModel::IsInsideObject` INSIDE). For a point in the pool that is group 75
(the bed or the platform), whose `iLiquid` is null; `GetLiquidLevel` of that group answers no liquid, so
`TerrainInfo::GetLiquidStatus` / `GetFullTerrainStatusForPosition` (src/server/game/Maps/TerrainMgr.cpp:643) see none:
no swimming, no LiquidType spell, `map liquid no` in every Deadly Venom line of i1712ae. The mmap generator reads every
group's liquid on its own, which is why the navmesh has the surface and the runtime does not.

## What fixing the liquid needs (proposal, not in this branch)
No re-extraction: the data already holds the liquid. A core change in the vmap lookup: when the group the ray hits has
no liquid at (x, y), take the liquid of another group of the same model whose bound contains the point and whose
`WmoLiquid::GetLiquidHeight` answers at (x, y) (the client's per-group liquid test). It changes liquid status on every
map with such WMOs, so it needs its own run (swimming bots, the LiquidType spell 1315732 replacing a scripted Deadly
Venom, mmaps unchanged).
