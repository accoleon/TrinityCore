# Stormwind Stockade (map 34): the mmap/vmap lines, and what the "no walk" failures actually are

Slice `nodewalk` — stack `stacks/nodewalk`, branch `slice/nodewalk`, binary
`TrinityCore rev. 16489982b995 2026-09-29 17:48:38 -0700 (bots branch)` (the same rev the live image
runs). One live self-queued 5-bot run of LFG dungeon **12** (The Stockade, instance map **34**), with
the map/mmap loggers on. Raw windows: `mmap-map34.txt`, `wedge-window.txt`, `joined-probe-window.txt`,
`archive-run.txt`, `boot-and-queue.txt`.

`Appender.Server=2,2,0,/logs/Server.log,w` carries **no timestamp field** (flags `0`), so every window
is quoted with its line number in `stacks/nodewalk/logs/worldserver/Server.log` and the wall-clock time
the window was read. Also note: `reload config` re-opens that `w`-mode appender, which **truncates**
the file — the windows here were copied out as they were produced, and the map-34 tile lines below are
verbatim from the boot before the first reload.

## 1. Loggers turned on

```
Logger.mmaps.tiles=1,Server      # TerrainInfo::LoadMMapImpl: DEBUG "MMAP loaded", WARN "Could not load MMAP"
Logger.maps=3,Server             # TerrainInfo::LoadVMap: ERROR "Could not load VMAP"
Logger.maps.mmaps=1,Server       # PathGenerator: the BuildPolyPath case, for the joined windows
Bot.Dungeon.* kept at the live values except where a line says otherwise
```

The archived run had neither: `Logger.mmaps=3,Server` (the live conf) already carried the *warn* but
not the *debug* line, and the run's `Server.log` shows neither half. That is why the archived evidence
had no tile lines at all.

## 2. The server's own map-34 tile lines

Verbatim (`mmap-map34.txt`), from the boot that stood the instance up:

```
1036: MMAP loaded name:Stormwind Stockade, id:34, x:31, y:31 (mmap rep.: x:31, y:31)
2134: MMAP loaded name:Stormwind Stockade, id:34, x:32, y:32 (mmap rep.: x:32, y:32)
2135: MMAP loaded name:Stormwind Stockade, id:34, x:32, y:31 (mmap rep.: x:32, y:31)
2136: Could not load MMAP name:Stormwind Stockade, id:34, x:32, y:30 (mmap rep.: x:32, y:30) result: 2
2137: MMAP loaded name:Stormwind Stockade, id:34, x:31, y:32 (mmap rep.: x:31, y:32)
2138: Could not load MMAP name:Stormwind Stockade, id:34, x:31, y:30 (mmap rep.: x:31, y:30) result: 2
2139: Could not load MMAP name:Stormwind Stockade, id:34, x:30, y:32 (mmap rep.: x:30, y:32) result: 2
2140: Could not load MMAP name:Stormwind Stockade, id:34, x:30, y:31 (mmap rep.: x:30, y:31) result: 2
2141: Could not load MMAP name:Stormwind Stockade, id:34, x:30, y:30 (mmap rep.: x:30, y:30) result: 2
3248: Could not load MMAP name:Stormwind Stockade, id:34, x:32, y:33 (mmap rep.: x:32, y:33) result: 2
3249: Could not load MMAP name:Stormwind Stockade, id:34, x:31, y:33 (mmap rep.: x:31, y:33) result: 2
3250: Could not load MMAP name:Stormwind Stockade, id:34, x:30, y:33 (mmap rep.: x:30, y:33) result: 2
```

12 requests (a 3-wide × 4-tall block), 4 load, 8 are `result: 2` = `MMAP::LoadResult::FileNotFound`.
The vmap half of the same boot has two ERROR lines, both for **other** maps — none for map 34:

```
1705: Could not load VMAP name:Karazhan Catacombs, id:1533, x:28, y:31 (vmap rep.: x:28, y:31)
1708: Could not load VMAP name:Karazhan Catacombs - HoA Scenario, id:2232, x:28, y:31 (vmap rep.: x:28, y:31)
```

Tile coverage (server's own index, `GridDefines.h:160-177` + `Map.cpp:296-299`;
`g = 63 - trunc((v - 266.66667)/533.33333 + 32.5)`):

| tile index | coordinate range |
|---|---|
| 30 | `[  533.33, 1066.67)` |
| 31 | `[    0.00,  533.33)` |
| 32 | `[ -533.33,    0.00)` |
| 33 | `[-1066.67, -533.33)` |

| requested (x,y) | file (`data/mmaps/`) | size | verdict | is its coordinate range ever occupied by the instance? |
|---|---|---|---|---|
| (31,31) | `0034_31_31.mmtile` | 82 988 B | loads, **real** | yes — the instance's interior |
| (31,32) | `0034_31_32.mmtile` | 84 596 B | loads, **real** | yes — its negative-y half |
| (32,31) | `0034_32_31.mmtile` | 2 248 B | loads, **stub** | no — x ∈ [-533,0) |
| (32,32) | `0034_32_32.mmtile` | 1 068 B | loads, **stub** | no — both axes |
| (30,30) (30,31) (30,32) (30,33) | — | — | **missing** (result 2) | no — x ≥ 533 |
| (31,30) (31,33) | — | — | **missing** | no — y ≥ 533 / y ≤ -533 |
| (32,30) (32,33) | — | — | **missing** | no |

## 3. Everything the instance owns is in the two real tiles

`world.creature` on map 34: **143 spawns**, `x ∈ [66.8395, 190.948]`, `y ∈ [-143.828, 135.636]`,
`z ∈ [-35.1896, -22.9799]` → every spawn has `gx = 31` and `gy ∈ {31,32}`, i.e. tile **(31,31) or
(31,32)** — the two tiles that load and are real. Not one spawn, guide point or entrance coordinate
falls in a missing tile (x ≥ 533, y ≥ 533, y ≤ −533 are 390+ yd outside the instance) or in a stub.

Failing targets of the probes, with their own spawn extents (`world.creature`):

| entry | name | spawns | x | y | z | tile |
|---|---|---|---|---|---|---|
| 46375 | Rowdy Troublemaker | 5 | 99.0–162.0 | -1.1–5.8 | -25.6–-25.5 | (31,31)/(31,32) |
| 46379 | Vicious Thug | 7 | 104.8–151.8 | -29.1–21.9 | -26.5–-24.4 | (31,31)/(31,32) |
| 46382 | Petty Criminal | 18 | 93.2–133.8 | -31.4–24.6 | -26.4–-25.5 | (31,31)/(31,32) |
| 46248 | Riverpaw Basher | 6 | 118.1–179.9 | 40.8–111.9 | -35.1–-33.9 | (31,31) |
| 46251 | Riverpaw Looter | 9 | 114.6–190.9 | 39.6–131.6 | -35.1–-33.9 | (31,31) |
| 46252 | Riverpaw Shaman | 6 | 112.9–178.4 | 42.6–135.6 | -35.1–-33.9 | (31,31) |
| 46260 | Searing Destroyer | 6 | 89.6–146.6 | -143.8–-39.0 | -35.2–-33.9 | (31,32) |

## 4. The coordinate frame (the guide, the entrance, the spawns — one frame)

`characters.bot_guide_step` for the Stockade guide (54 rows):

| `coord_frame` | `coord_map` | `instance_map` | `floor` | rows | `world_x`/`world_y` |
|---|---|---|---|---|---|
| `zone` | `The Stockade` | 34 | 1 | 16 | present (raw `x`,`y` too) |
| `zone` | `The Stockade` | 34 | NULL | 3 | NULL (raw `x`,`y` only) |
| NULL | NULL | 34 | 1 | 32 | present |
| NULL | NULL | 34 | NULL | 3 | NULL |

48 of 54 rows carry resolved `world_x`/`world_y`; the `zone`-framed rows carry **both** the raw UI-map
percent and the resolved pair (step 0: `x=50.1, y=68.2` → `world_x=48.6991, world_y=0.367353`), i.e.
the compiler resolves through the client's own `UiMapAssignment` and the two frames agree. Every
positioned row is `floor 1`.

The run's entrance is `world.world_safe_locs` row **ID 3599, MapID 34, LocX 56.6821, LocY 0.62376,
LocZ -19.2691, Comment 'Stormwind Jail Entrance Target'** — the same coordinate the run logs:

```
3901: Bot 'Everard': the run of group Party-0-000000000001 is on map 34 - its entrance (the point a wipe re-forms the party at) is (56.7, 0.6, -19.3)
10360: Bot 'Hadrian' came back by the dungeon death rule: it was dead for 26.5 s on map 34 and stands at the dungeon entrance (56.7, 0.6, -19.3) world_safe_loc 3599 (Death.DungeonReviveAtEntrance)
```

| point | (x, y, z) | tile | exists? | nearest `world.creature` spawn |
|---|---|---|---|---|
| entrance (safe_loc 3599) | 56.6821, 0.62376, **-19.2691** | (31,31) | real, 82 988 B | (66.8395, 0.8204, **-22.9799**), 10.2 yd |
| guide step 0 | 48.6991, 0.367353 | (31,31) | real | 18.1 yd from the same spawn |
| guide step 1 objective | 145.506, 0.745506 | (31,31) | real | — |
| guide step 2 kill Randolph Moloch | 172.229, -2.27972 | (31,32) | real | — |
| guide step 3/7 kill Lord Overheat | 99.6238, -116.482 | (31,32) | real | — |
| guide step 6 kill Hogger | 152.565, 106.25 | (31,31) | real | — |
| where the party physically stands at the entrance | 57.0, 0.6, **-18.5** (death line) | (31,31) | real | — |

So: the guide's points and the spawns **are** in the same frame, and both land in the two real tiles.
The entrance coordinate sits **0.77 yd below** where the party physically stands (z -18.5) and
**3.7 yd above** the nearest spawn's floor (-22.98); the packs it probes live at **-25.5 … -26.5**.

## 5. The run (and the two states that decide whether it wedges)

Self-queued with `Bot.Dungeon.Enabled=1`, `QueueWithoutPlayer=1`, `DungeonId=12`, `PartySize=5`,
`Bot.AutoLogin.Min/Max=8`, every online bot moved onto the timeline a Classic dungeon needs (record 5,
cata — the client ships no record whose own era is classic), and the compiled data imported into the
slice's own DB (`0 dungeon guide(s)` / `198 dungeon guide(s)` are the two states compared below):

```
Bot 'Trailbot' is not a dungeon-queue candidate for dungeon 12: a Chromie Time timeline outside its era.   (all 8, until .bots chromietime <bot> cata)
Only 0/5 bots could be seated for the dungeon 12 queue: ... 8 of the 8 online bot(s) were passed over (0 outside its level band, 8 outside its era, ...)
Bot 'Trailbot' is now in Chromie Time 5 (cata)
Bot guide manager loaded 1248 route candidate(s), ... 198 dungeon guide(s) keyed by instance map
Bot rotation manager loaded 2 strategy(ies), 53 spec ladder(s), 597 step(s), 154 condition(s), ...; default strategy 'native'
```

| state | what the puller does | outcome |
|---|---|---|
| **guide loaded** (`198 dungeon guide(s)`), live cap `MaxPackSize = 5` | walks the guide (`Bot 'Trailbot' walks the party to guide step 2 ('Randolph Moloch', kill floor 1) at (172.2, -2.3) - 34 yd to go`), and the pack finder is only reached for steps with no named target | pulls from 41 kills up, **0 `no walk` lines in the whole run** |
| **no guide** (`0 dungeon guide(s)`, the archived run's state — the same `is in a dungeon run on map 34 with no compiled dungeon guide: the puller advances by the proximity pack finder` line the archive prints), archived cap `MaxPackSize = 3` | probes the packs from where it stands; the run's entrance is the LFG/trigger point | **784 `no walk` lines**, run wedges (0 pulls) — the archive's symptom, reproduced |
| no guide, `MaxPackSize = 30` | same probes, cap lets everything through | the first reachable pack is pulled immediately and the party gets moving; **0 `no walk`** |

## 6. The failures: count, coordinates, and the pathfinder's own verdict

Per-failure table (the window with `maps.mmaps` on is the one with the run stated):

| bot / step | (x, y, z) the probe asked from | tile | exists? | size | real/stub? | target(s) | failures |
|---|---|---|---|---|---|---|---|
| `Nolen` — puller, unguided pack finder, run step "advance by the proximity pack finder" | 56.7, 0.6, **-19.3** (= the run's entrance, `world_safe_locs` 3599) | (31,31) | yes (`MMAP loaded`) | 82 988 B | **real** | Petty Criminal 46382 (522×), Vicious Thug 46379 (262×) | **784** |
| same, earlier window of the same run | 56.7, 0.6, -19.3 | (31,31) | yes | 82 988 B | real | Petty Criminal 14, Vicious Thug 7 | 21 |
| same | 75.8–76.5, 1.5, -24.6…-24.7 | (31,31) | yes | 82 988 B | real | Searing Destroyer 10, Riverpaw Shaman 5 | 15 |
| same | 129.0–131.2, 18.5–35.4, -28.2…-32.9 | (31,31) | yes | 82 988 B | real | Riverpaw Basher, Riverpaw Looter | 172 |
| same | 133.6–134.9, 49.9–54.4, -33.2…-33.4 | (31,31) | yes | 82 988 B | real | Riverpaw Basher, Riverpaw Looter | 36 |
| `Trailbot` — same row in the archived run (`archive-run.txt`) | 56.7, 0.6, -19.3 | (31,31) | yes | 82 988 B | real | Petty Criminal 359×, Vicious Thug 180× | **539** |

(the 21 + 15 + 172 + 36 above are the whole earlier window: 244.)

Every failing *point* — the probe's start — is in tile (31,31), the loaded, real 82 988-byte tile.
Every failing *target* spawns in (31,31)/(31,32) (table in §3). No failure names a missing or stub tile.

Windows in `wedge-window.txt` and `joined-probe-window.txt`:

* **784** lines `the pathfinder finds no walk from (…)`, **one** distinct from-coordinate —
  `(56.7, 0.6, -19.3)`, i.e. the run's entrance — and **two** distinct targets:
  `Petty Criminal` (46382) **522×** and `Vicious Thug` (46379) **262×**.
* An earlier window of the same run (before `maps.mmaps` was on) had **244** lines over several
  from-coordinates — `(56.7, 0.6, -19.3)`, `(75.8–76.5, 1.5, -24.6…-24.7)`, `(129.0–135.0, 18.5–54.4,
  -28.2…-33.2)` — and six targets: Riverpaw Basher 106, Riverpaw Looter 102, Petty Criminal 14,
  Searing Destroyer 10, Vicious Thug 7, Riverpaw Shaman 5.
* The archived run's own copy of the symptom (`archive-run.txt`): **539** lines, **one** coordinate
  (`(56.7, 0.6, -19.3)`) and **two** targets, `359 × Petty Criminal` + `180 × Vicious Thug`, then
  `Bot 'Trailbot' holds the run: no fightable creature within 60 yd of the party on map 34`.

### Per-failure verdict (the log's own decomposition)

Every one of the 784 failures is paired with the pathfinder's own case line:

```
++ BuildPolyPath :: (!startPolyFound && !endPolyFound)  ||  Bot 'Nolen' passes over 'Vicious Thug' (entry 46379): the pathfinder finds no walk from (56.7, 0.6, -19.3) to it
```

784 / 784 of them. That branch is reachable **only when `startPoly` was not found** (the cases above
it cover `startPolyFound && endPolyFound` and `startPolyFound && !endPolyFound`,
`PathGenerator.cpp:334/345/420`), and `GetPolyByLocation` only gives up after **both** search boxes
fail — `{3,5,3}` and then the same box with the vertical extent widened to 50
(`PathGenerator.cpp:141,152`; detour's axes are `(y, z, x)`, so the 5/50 is the **vertical** one, set
by `startPoint = {startPos.y, startPos.z, startPos.x}` at line 169). So for the puller's point there is
**no navmesh polygon within 3 yd in x/y and 50 yd in z** — the entrance's column is empty in the mesh,
not merely at the wrong height (the z ordering above explains why the point sits between the party's
own floor and the packs' floor, but a ±50 yd box rules the height out as the reason on its own).

With no start poly the pathfinder falls back to the **`_useRaycast` straight-line** path, and the
failure is that build: the failing probes are the ones whose straight line yields nothing —

```
++ PathGenerator::BuildPointPath FAILED! path sized 74 returned
++ BuildShortcut :: making shortcut
Bot 'Nolen' passes over 'Petty Criminal' (entry 46382): the pathfinder finds no walk from (56.7, 0.6, -19.3) to it
```

— while the very same case line, for a different pack in the same window, yields a real path and the
pull proceeds:

```
++ BuildPolyPath :: (!startPolyFound && !endPolyFound)
++ PathGenerator::BuildPointPath path type 1 size 36 poly-size 34
Bot 'Nolen' pulling 'Searing Destroyer' (entry 46260) with 3 in the pack, at (100.1, -39.3) map 34 - pull 1 of the run
```

**Verdict: (ii) — the tile is loaded and real but there is no poly at the queried point.** Precisely:
tile **(31,31)** (`0034_31_31.mmtile`, 82 988 B, logged `MMAP loaded`) covers the entrance, the guide's
first points and every creature spawn near it — the data is complete and the request set is right
(the 8 missing tiles cover coordinates the instance never occupies; all queries here are inside the two
real tiles). What is missing is the **mesh under the run's entrance coordinate**: the LFG/trigger
entrance `world_safe_locs 3599` = `(56.6821, 0.62376, -19.2691)` has no polygon in its column, so every
pack probe from it is an off-mesh query decided by the straight-line raycast — and the packs whose ray
fails are "passed over" as `the pathfinder finds no walk`. The entrance's z (-19.2691) sits between the
party's own floor (-18.5, where they physically stand) and the packs' floor (-25.5…-26.5), 10.2 yd from
the nearest spawn.

Not (i): the failures are not requests for tiles the instance never occupies — every failing point, both
ends, is inside tiles (31,31)/(31,32), and the only tiles the server asked for and failed to load are
x ≥ 533 / y ≥ 533 / y ≤ −533, which the instance never occupies (the tile table above).

## 7. What this leaves (handed back, not fixed)

* The probes only ever ask the *puller's own* position, and at the start of a run that is the
  `world_safe_locs` entrance point — a coordinate with no navmesh polygon under it. A run whose
  cap-passing candidates all fail the raycast cannot start moving, and the appender never re-asks from
  a point that *is* on the mesh (the archive: 539 failures over a whole run, nothing pulled).
* The live configuration does not show it: with `MaxPackSize = 5` (live) or with the compiled guide
  loaded (the puller walks the guide's own points, which are inside the mesh), the first move happens
  and every later probe is answered normally. The archived wedge needs the archived cap (3) *and* no
  compiled guide — which is exactly the fresh-slice state `AGENTS.md` warns about.
* No code change was made: the data is complete, the index is right, and what the log shows is a
  mesh hole under the entrance coordinate that the pack-finder probe inherits as its start point.
