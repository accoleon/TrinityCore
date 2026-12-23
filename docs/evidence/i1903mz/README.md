# i1903mz: the long world ticks of the full keys

Source: the eight full keys of `docs/evidence/i1903mj` (build 4e9c0cc22f70, run_id 3). The server had logged a `BOTPERF_STALL` row for every
update of 150 ms or more and `BOTPERF_STACK` rows (call stacks as offsets into the binary) while it ran. The same revision was built again
from the shared compiler cache to name the offsets (`readers/stacks.py`); `readers/ticks.py` dates each world tick over 200 ms with the
events of its second: `tables/ticks.txt`.

No party ran in this slice.

## World ticks over 200 ms, by cause (21, of which 5 at the boot and the staging, 16 from the end of the first key on)

| cause | ticks | longest | what happened in the second |
|---|---|---|---|
| ground files (heights, vmap tiles and models, navmesh tiles) read from the disk inside an update | 13 | 1724, 1582, 706, 482, 456 ms | 2 to 3 s after a finished party is sent out of the dungeon its five bots arrive in the open world; afterwards their walks, flights and portals; two are ships changing maps, one is a planned flight line (`BotTravelMgr::PlanOpenFlight`) |
| an index over every spell, built by the first caller | 2 | 1433, 760 ms | the first `use` step of an owned-summon quest after the keys (1433, map 1); the first stage file with gear (760, GM command) |
| an index over every spawn, built by the first caller | 2 | 379, 255 ms | the first bots after the boot (map 0 and 2444); the first stalled-run probe of a dungeon |
| grid objects created and files read at the first logins | 1 | 268 ms | boot |
| a gear set chosen over every item | 1 | 214 ms | the staging's gear |
| the machine: three dungeon maps waited 187 to 193 of 200 ms for a processor | 1 | 248 ms | nothing in the events; other slices were building |
| not named by the files: no map over 150 ms, the world thread waited for the map workers | 1 | 255 ms | nothing in the events |

The long ticks come at the end of the keys because the parties that finish leave for the open world, whose files nobody had read, while
the other keys still run. The database, the event writer, path searches and routes have no sample in any of them.

The machine makes them longer: in the 1433 ms tick the map thread worked 549 ms and waited 865 ms for a processor.

- `RAW-WINDOWS.md`: raw files and md5
- `boot.txt`: the build's boot, a far teleport and the unit cases

## Corrections

- Ground files: `TerrainReadAhead` reads heights, vmap tiles with their models and navmesh tiles on its own thread, so an update that loads the
  grid finds them in the system's memory. Asked for by `TerrainInfo::ReadAhead`: round a player at every new cell (`Map::ReadGroundAhead`), at the
  end of a bot's far teleport, at a guide step's point before it is resolved, and 15 s before a ship changes maps.
- A bot's far teleport is acknowledged once those files are read, after 5 s at the latest (`BotMgr::AcknowledgeTeleport`); the map it left does not unload meanwhile.
- The indexes over spells, spawns and SmartAI rows are built at the start (561 ms on this boot) instead of by the first caller.
- `BOTPERF_STALL` ends with `longest=<timer>:<ms>,...`; a long `world_maps` is followed by `BOTPERF_MAPS` with its longest maps, their start and the
  number of threads.

## Not shown here

That the files are read in time under load: the far transfers of `boot.txt` ran with files that may already have been in memory. The next full keys show it:
`BOTPERF_STALL world_tick` rows after the first finished key, and `BOTPERF_STACK` frames under `BotMgr::AcknowledgeTeleport` or `Map::EnsureGridCreated`.

## Open

- Creating a grid's objects, and linking its navmesh tile, still happens in the update that needs it. Models of a grid's gameobjects are not read ahead.
- `BotTravelMgr::PlanOpenFlight` probes heights along a line farther than the grids round the bot.
- `BotGearMgr::ProvisionSpecSet` walks every item in one update (151 ms); the first stage file with gear indexes the enchanting spells (GM command).
- A bot's login (`Player::LoadFromDB`) and near teleports over a long distance do not wait for the ground files.
