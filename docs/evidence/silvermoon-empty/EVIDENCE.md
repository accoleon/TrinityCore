# Why the Midnight Silvermoon hub is empty — evidence

Slice `smempty` (worktree `stacks/active/smempty/tree`, branch `slice/smempty` off `bots`), 2026-10-02.
Client: build 12.1.0.69933, container-local headless compositor, driven with `./client.sh smempty`.
Character: `Amelia` (account 1, security 3) on the slice's worldserver (this repo's `bots` binary,
slice world DB = clone of the stack template; TDB 1210.26091 family).

## Verdict

**Cause: missing TDB content — dominant and primary.** The Midnight hub was never authored as a city;
what the shipped world DB contains for the whole Midnight Silvermoon zone is a handful of scenario /
cosmetic props. It is *not* phase wiring, *not* a server-side spawn/load failure, and *not* the client
being on the wrong map or phase.

Secondary finding, independent of the above: **two of the three authored hub NPCs are deliberately
untargetable and nameplate-suppressed by TDB template flags**, so a client-side "who is here" audit
(e.g. `/target`, nameplate counts, NPC scanners) under-reports the hub to a single NPC even though the
other two exist and render.

## 1. Client-side ground truth — the right place, rendered, no crowd

Placed with the world DB's own transport row: `.tele name Amelia SilvermoonCityMidnight`
(`game_tele` -> map 0, 8315.89 -4616.47 18.6665). Then, from the client:

```
/run print('ZONE', GetZoneText(), GetSubZoneText())        -> ZONE Silvermoon City The Bazaar
/run print('MAP',   C_Map.GetBestMapForUnit('player'))     -> 2393   (Silvermoon City, "The Bazaar")
```

Artifacts: `plaza-final.png` and its native-resolution crop `plaza_tents.jpg`.
The Bazaar plaza **renders** (dais, ring railing, tents, torches, tables), and it is **empty of any
crowd/objects**: no vendors, no guards, no flight master, no benches/crates, nothing to interact with
across the whole plaza. Three humanoid NPC models stand together on the far dais (44–53 yd away).

Local fixes: `docs/evidence/silvermoon-empty/` (see "Artifacts" below).

## 2. Phasing is wired and *passing* — not the cause

* The character's live phase set (`.gps`, artifact `gps` screenshots from this session) is
  **27428 + 27731** — exactly the two area phases of the hub (`world.phase_area`: 15969 -> 27428,
  16079 -> 27731).
* `world.corridor`: `phase_area` maps **16079 -> 27731**, guarded by a condition
  `(26,27731,16079 | 47 | QUESTSTATE 88719 | rewarded | Negative=1)`.
* The four area-16079 spawns (`11000000..11000003`) *all* carry
  `phaseId=27731, phaseUseFlags=0, phaseGroup=0`, so the character's phase set intersects theirs.
* Live proof the gate is open: after `/target Image of Lady Liadrin`, `.npc info` returns the **live
  creature** at `8271.910156 -4645.439941 18.749901`, byte-identical to spawn `11000002`'s `creature`
  row, with `Flags Extra: 0 / NPC Flags: 3 / * has gossip menu (0x1) / * is quest giver (0x2)`
  (artifact `plates-final.png` / `chat_final.jpg`).

So phasing is functional and the phase-gated hub NPCs *are* delivered to this client.
(Fragility worth noting, not the cause: area 16079's phase requires quest 88719 to be **rewarded** —
`NegativeCondition=1` — so a character that has not done that quest gets no hub NPCs at all.)

## 3. Why `/target` finds only one of the three hub NPCs — TDB client flags

`/target` discrimination transcript (artifact `hub-npc-target.png`, readable crop `hubtarget.jpg`):

```
/target High Exarch Turalyon   -> T1 none
/target Image of Lady Liadrin  -> T2 Image of Lady Liadrin      (selected)
/target High Exarch Turalyon   -> B  Image of Lady Liadrin      (unchanged => not found)
/target Lor                    -> C  Image of Lady Liadrin      (unchanged => not found)
/run print('ZONE',...)         -> ZONE Silvermoon City The Bazaar
```

This is not a missing spawn: it is a **template property**. `world.creature_template`:

| entry | name | npcflag | unit_flags | unit_flags2 | unit_flags3 | `creature_template_addon.auras` |
|---|---|---|---|---|---|---|
| 241677 | Image of Lady Liadrin | 3 | 768 | 2048 (0x800) | 0 | 1227721 1261314 |
| 242177 | High Exarch Turalyon   | 0 | 768 | **67127296 = 0x04004800** | **16777216 = 0x01000000** | 1229378 |
| 242175 | Lor'themar Theron      | 0 | 768 | **67127296 = 0x04004800** | **16777216 = 0x01000000** | 1229378 |
| 252524 | Generic Bunny          | 0 | 33555200 | 2048 | 32768 | 1256029 |

* `0x04000000` = `UNIT_FLAG2_UNTARGETABLE_BY_CLIENT` (`src/server/game/Entities/Unit/UnitDefines.h:243`)
* `0x01000000` = `UNIT_FLAG3_FORCE_HIDE_NAMEPLATE`  (`.../UnitDefines.h:293`)

Spell 1229378 resolves to **"Spectral Form"** (client DB2 `SpellName`). These two are named,
spawned, rendered stage dressing — present in the world, but un-selectable by the client and with
nameplates suppressed. Their `creature` rows are otherwise **identical** to the visible one
(map 0, area 16079, phaseId 27731, phaseUseFlags 0, spawnDifficulties `0`, terrainSwapMap -1), which
is exactly why the differentiator had to be the template, not the spawn.

## 4. Not a server-side spawn/load failure

* `worldserver` log: **0** occurrences of guids `1100000[0-3]`, `1100075[2-4]` or entries
  `242175/242177/241677/252524` — no "skipped", no load error naming them.
* Templates and models exist: `creature_template_model` gives display ids 136435 (241677),
  17122 (242175), 141146 (242177), 128822/64074 (scouting maps), 64062 (bunny).
* `world.conditions` has **no** row for those entries or guids (17 414 rows in the table scanned).
* No `pool_members` row and no `spawn_group` row for any of the nine hub-area guids
  (95 663 `spawn_group` rows exist, so the queries are meaningful) — no pool/group activation gate.
* `spawnDifficulties='0'` is valid for map 0 (`ObjectMgr::LoadCreatures` ->
  `ParseSpawnDifficulties`, `ObjectMgr.cpp:2176-2218`); an empty result would log
  "not spawned in any difficulty, skipped" — it does not.
* Live server view: `.list respawns 60` reports **no** awaiting-respawn creature, gameobject or
  areatrigger within 60 yd (artifact `list-respawns60.png`) — nothing there is dead/despawned; and
  `.npc info` (above) proves a live creature object.
* The only 61 `... does not exist` lines in the log are `SpellScriptBase::ValidateSpellInfo`
  spell-script noise, unrelated to creatures.

## 5. Deficit quantification

Shipped content (`world`) for the Midnight hub:

| scope | creature rows | gameobject rows |
|---|---|---|
| zone 15969, the whole of Midnight Silvermoon | **7** | **0** |
| area 16079 (the plaza) | 4 (3 lore NPCs + 1 `Generic Bunny` trigger) | 0 |
| area 16333 | 3 (2 "Scouting Map" props + 1 quest NPC) | 0 |
| box map 0, x 7500..9000, y -5300..-4100 (generous hub box) | 9 (incl. 2 Eversong Spirit Healers in 15968) | 0 |
| map 1818 (the `AreaTable` scenario variant) | 0 | 0 |

No other in-repo source authors it: `local_sql_fixes/**` contains no reference to `15969`; the
vendored third-party core SQL trees (`third-party-cores/*/sql`, ~4.2 GB each) were not exhaustively
diffed, but their custom-content trees carry no Silvermoon hub data.

A functional capital needs hundreds of creature rows (guards, vendors, trainers, flight master,
innkeeper, quest NPCs) and thousands of gameobject rows (mailbox, benches, crates, lamps, banners,
city props). None of that exists. **This is content authoring, not a wiring defect — no fix was
applied** (and none is in scope: authoring a city is out of bounds for this investigation).

## Artifacts

| file | what it shows |
|---|---|
| `hub-npc-target.png` / `hubtarget.jpg` | `/target` discrimination transcript: T1 none / T2 Image of Lady Liadrin / B,C unchanged |
| `plaza-final.png` / `plaza_tents.jpg` | the Bazaar plaza in the client: rendered, no crowd; three NPC models on the far dais |
| `plates-final.png` / `chat_final.jpg` | `.npc info` output for spawn 11000002 + `nameplate` count 0 |
| `list-respawns60.png` / `respawns60.jpg` | `.list respawns 60`: no awaiting-respawn creature/gameobject/areatrigger within 60 yd |
| `gps*.png` | `.gps`: character in zone 15969 / area 16079, phases 27428 + 27731 |

Commands used (all inside the slice): `.tele name Amelia SilvermoonCityMidnight`,
`.go xyz`, `/run print(...)`, `/target <name>`, `.npc info`, `.list respawns 60`,
`wow_stack op=db` queries, `wow_stack op=logs grep=...`, `wow_db2 get SpellName`.
