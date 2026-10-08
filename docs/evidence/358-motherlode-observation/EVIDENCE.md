# Roadmap item 358 — does The MOTHERLODE!! (map 1594) populate in-world?

Slice: `mlobs358` (`slice/mlobs358`, worktree `stacks/active/mlobs358/tree`, base `bots` @
`4dffd00d7f9a` — the item-358 port's own tip).
Driven binary: `TrinityCore rev. 4dffd00d7f9a 2026-10-07 22:01:06 -0700 (bots branch) (Linux, x86_64,
Release, Static)`.
Observation only — no SQL, no C++, no config was changed by this run. The slice's world DB is a reflink
of live, so the port's rows are the live ones.

**Verdict: map 1594 populates. The ported block is live in-world, renderable and selectable.** The two
earlier "empty frame" observations (the port's Phase-B capture and this slice's first attempt) are both
artifacts of *where the camera was*, not of missing spawns — and the port's own capture was not taken on
map 1594 at all (see "Why the port's capture shows no NPC" below). Details in the verdict paragraph at
the end.

## DB facts (slice `mlobs358`, reflink of live)

```
SELECT COUNT(*) FROM creature WHERE map=1594;          ->  544
SELECT script FROM instance_template WHERE map=1594;   ->  custom_instance_the_motherlode
```

The four migrations re-applied on this slice's first boot (its DB template was captured 2026-10-01,
before the port), from `logs/worldserver/Server.log`:

```
>> Applying update "2026_10_07_18_world_motherlode_main.sql" '3A94EA4'...
>> Applying update "2026_10_07_19_world_motherlode_spawns.sql" '61C1171'...
>> Applying update "2026_10_07_20_world_motherlode_loot.sql" 'C4F67F3'...
>> Applying update "2026_10_07_21_world_motherlode_creature_text.sql" '3498B37'...
World initialized in 0 minutes 11 seconds
```

The anchor row (the `.go` target of the port's capture), `SELECT * FROM creature WHERE guid=70033281`:

```
guid=70033281 id=137716 map=1594 zoneId=8064 areaId=9729 spawnDifficulties='1,2,8,23'
phaseUseFlags=0 PhaseId=0 PhaseGroup=0 terrainSwapMap=-1 modelid=0 equipment_id=0
position_x=593.956 position_y=-3581.68 position_z=0.984246 orientation=3.79526
spawntimesecs=3600 wander_distance=10 currentwaypoint=0 curHealthPct=NULL
MovementType=1 npcflag=NULL unit_flags=NULL unit_flags2=NULL unit_flags3=NULL
ScriptName= StringId=0 VerifiedBuild=NULL
```

`MovementType=1` + `wander_distance=10` matter below: the creature moves, so "not at the spawn point"
is expected.

## Step 0 — the teleport only works on a non-Death-Knight character

The slice's client auto-logs in as `Chana` — a **level 9 Human Death Knight standing in Acherus (map
609)**, whose starting-zone leash reverts any teleport out of Ebon Hold. Reproduced twice, from
`logs/worldserver/GM.log` (the position printed is the player's at command time; the `gps` after each
`go` shows the player did not move):

```
2026-10-08_05:13:29 Command: go xyz 593.956 -3581.68 0.984246 1594 [Player: Chana (Player-1-00000001) (Account: 1) X: 2413.8528 Y: -5621.6577 Z: 376.80643 Map: 609 (Ebon Hold) Area: 4342 (Acherus: The Ebon Hold) Zone: Plaguelands: The Scarlet Enclave Selected:  (0000000000000000)]
2026-10-08_05:13:33 Command: list creature 137716 10 [Player: Chana (Player-1-00000001) (Account: 1) X: 2413.8528 Y: -5621.6577 Z: 376.80643 Map: 609 (Ebon Hold) Area: 4342 (Acherus: The Ebon Hold) Zone: Plaguelands: The Scarlet Enclave Selected:  (0000000000000000)]
2026-10-08_05:14:17 Command: gps [Player: Chana (Player-1-00000001) (Account: 1) X: 2413.8528 Y: -5621.6577 Z: 376.80643 Map: 609 (Ebon Hold) Area: 4342 (Acherus: The Ebon Hold) Zone: Plaguelands: The Scarlet Enclave Selected:  (0000000000000000)]
2026-10-08_05:14:44 Command: go xyz -8842 626 94 0 [Player: Chana (Player-1-00000001) (Account: 1) X: 2413.8528 Y: -5621.6577 Z: 376.80643 Map: 609 (Ebon Hold) Area: 4342 (Acherus: The Ebon Hold) Zone: Plaguelands: The Scarlet Enclave Selected:  (0000000000000000)]
2026-10-08_05:14:47 Command: gps [Player: Chana (Player-1-00000001) (Account: 1) X: 2413.8528 Y: -5621.6577 Z: 376.80643 Map: 609 (Ebon Hold) Area: 4342 (Acherus: The Ebon Hold) Zone: Plaguelands: The Scarlet Enclave Selected:  (0000000000000000)]
```

Even `.go xyz -8842 626 94 0` (Stormwind, map 0) left her at map 609 — so this is the leash, not the
map id. The client shows it (`06-control-chana-go-reverted-ebon-hold.png`): the same Acherus hall as the
port's capture, with the chat line `Until you've escaped The Lich King's grasp, you cannot leave this
place!`.

`Chana` is guid 1 / account 1, `class=6` (Death Knight) — the same character the port's Phase-B run
used.

## Step 1 — `.go xyz 593.956 -3581.68 0.984246 1594`, on `Rayna` (guid 8, level 10 Human Warrior, map 0)

```
2026-10-08_05:16:01 Command: go xyz 593.956 -3581.68 0.984246 1594 [Player: Rayna (Player-1-00000008) (Account: 1) X: -8320.239 Y: 659.9956 Z: 97.42984 Map: 0 (Eastern Kingdoms) Area: 5150 (Dwarven District) Zone: Stormwind City Selected:  (0000000000000000)]
2026-10-08_05:16:10 Command: gps [Player: Rayna (Player-1-00000008) (Account: 1) X: 593.956 Y: -3581.68 Z: 0.9607629 Map: 1594 (The MOTHERLOLE!!) Area: 9729 (Platinum Sands) Zone: The MOTHERLOLE!! Selected:  (0000000000000000)]
```

The teleport lands: `Map: 1594 (The MOTHERLOLE!!) Area: 9729 (Platinum Sands)`. The client's own area
line reads `Platinum Sands` (`01-spawnpoint-map1594-ray.png`), and the client's `AreaTable.db2` agrees:
`get AreaTable 9729` → `AreaName=Platinum Sands ContinentID=1594 ZoneName=KezanDungeon ParentAreaID=8064`.
The character's landing Z (`0.9607629`) is byte-for-byte the spawn row's `position_z` (`0.984246` within
terrain smoothing) — the character is standing *on* guid 70033281.

## Step 2 — `.list creature 137716 10` (player on map 1594) — LIVE FORM

Verbatim, from `02-list-creature-137716-live-and-control-239630.png` (long lines wrapped by the chat
frame; the wrap is shown as a line break):

```
70033281 - [Bottom Feeder X:593.955994 Y:-3581.679932 Z:0.984246
    MapId:1594] Creature-0-1-1594-0-137716-0000000001 *
70033283 - [Bottom Feeder X:599.763000 Y:-3661.580078 Z:-4.809940
    MapId:1594] Creature-0-1-1594-0-137716-0000000003 *
70033313 - [Bottom Feeder X:601.607971 Y:-3741.889893 Z:-0.696237
    MapId:1594] Creature-0-1-1594-0-137716-00000000DC *
Found creatures 137716: 3
```

Every line carries the **runtime GUID** and the **alive `*`** — i.e. `liveFound == true` for all three.
The code has only one way to produce that text
(`src/server/scripts/Commands/cs_list.cpp:99-141`, template `LANG_CREATURE_LIST_CHAT` = world
`trinity_string` 515 = `%s - |cffffffff|Hcreature:%s|h[%s X:%f Y:%f Z:%f MapId:%d]|h|r %s %s`): it
looks the row's DB guid up in `handler->GetSession()->GetPlayer()->GetMap()->GetCreatureBySpawnIdStore()`
and passes `creature->GetGUID().ToString()` and `creature->IsAlive() ? "*" : " "`. The DB-row branch
(line 139) passes `""` for both. The three GUIDs decode through this tree's
`ObjectGuid::FormatWorldObject` (`src/server/game/Entities/Object/ObjectGuid.cpp:275-285`:
`<type>-<subType>-<realmId>-<mapId>-<serverId>-<entry>-<counter:10 hex>`) as
`Creature`/`0`/`1`/`1594`/`0`/`137716`/`{1,3,0xDC}` — map 1594, entry 137716, three distinct live
creatures.

## Step 3 — `.list creature 239630 5`, the negative control (map-0 innkeeper, player on 1594)

Same chat frame, verbatim:

```
11800200 - [Innkeeper Jovia X:8456.679688 Y:-4920.37
    MapId:0]
Found creatures 239630: 1
```

Nothing after the hyperlink's `]` — the DB-row form. So the oracle discriminates: the live form is not
an artifact of being logged in. **The oracle is informative.**

## Step 4 — move off the spawn point, look at it

`.go xyz 604 -3573 1.5 1594` (≈11 yd from guid 70033281):

```
2026-10-08_05:16:55 Command: go xyz 604 -3573 1.5 1594 [Player: Rayna (Player-1-00000008) (Account: 1) X: 593.956 Y: -3581.68 Z: 0.9607629 Map: 1594 (The MOTHERLOLE!!) Area: 9729 (Platinum Sands) Zone: The MOTHERLOLE!! Selected:  (0000000000000000)]
```

Capture: `03-offset-10yd-604-3573.png`.

`key tab` then `.npc info` → verbatim answer:

```
You should select a creature.
```

(Tab targets only *enemies*; the Bottom Feeders are neutral — this is why the port's Phase B also got
"Tab found no target".)

`/target Bottom Feeder` then `.npc info` → creature data (tail of the output; the chat frame shows the
last ~10 lines, the header scrolled off):

```
  Flags 8, PersonalGuid: 0000000000000000 (N/A)
Armor: 268
Position: 593.369324 -3583.022461 0.634295,
AIName:  ScriptName: 
Template StringID:  Spawn StringID: 
Script StringID: 
React state: AGGRESSIVE
Active AI: ReactorAI
Flags Extra: 0
NPC Flags: 0
MechanicImmuneMask: 0x0
```

A second `/target` + `.npc info` ~100 s later, same session, printed a **different position**
(`Position: 590.863281 -3577.637451 1.274448,`) — the creature is alive and wandering (matches
`wander_distance=10`). `Handler::HandleNpcInfoCommand` (`cs_npc.cpp:471-478`) prints
`You should select a creature.` when `getSelectedCreature()` is null, so this output is proof a creature
was selected and sent.

Client-side confirmation in the same frame, `/run print('TARGETGUID='..tostring(UnitGUID('target'))..'
NAME='..tostring(UnitName('target')))`:

```
TARGETGUID=Creature-0-1-1594-0-137716-0000000…      (truncated by the action-bar panel)
…Bottom Feeder
```

The client's own target GUID is the same `Creature-0-1-1594-0-137716-…` the server listed, and the unit
is named `Bottom Feeder`. Capture: `04-npcinfo-and-client-target-guid.png`.

Finally, with friendly nameplates on (`SetCVar('nameplateShowFriends',1)`), teleported to
`593.956 -3574.68 1.5 1594` (7 yd): the creature's **model is rendered in the world with a green
"Bottom Feeder" nameplate**, and the target frame draws `40 Bottom Feeder`. Capture:
`05-creature-rendered-nameplate.png`.

Nothing in this run was fixed or edited.

## Why the port's capture shows no NPC — and was not on map 1594

`docs/evidence/358-motherlode/20261007-215108-motherlode-go.png` (the port's Phase-B capture) is the
**same room** as this slice's `Chana` capture (`06-control-chana-go-reverted-ebon-hold.png`): area text
`Hall of Command`, map `The Ebon Hold`, the same DK quest log (`Report To Scourge Commander Thalanor` /
`The Emblazoned Runeblade` / `Into the Realm of Shadows`), the same purple portal and chains. The
`.go xyz … 1594` on `Chana` is recorded in `GM.log` but a following `.gps` shows she never left
`Map: 609`. So the port's "in-instance screenshot" is Acherus, not the Motherlode — there was no NPC
in frame because the character was never in map 1594 (the spell-area/permanent leash on the DK starting
experience reverts the teleport; the client prints `Until you've escaped The Lich King's grasp, you
cannot leave this place!`).

## Verdict

**Map 1594 populates from the block.** With a character actually on map 1594, `.list creature 137716 10`
returned all three `137716` spawns in the **live** form — a non-empty runtime GUID
(`Creature-0-1-1594-0-137716-…`) and the alive `*` — a form `cs_list.cpp` can only produce when
`GetPlayer()->GetMap()` (map 1594) holds the spawn in `Map::GetCreatureBySpawnIdStore()`; the map-0
control entry printed the DB-row form in the same session, so the oracle is sensitive, and the
`spawnDifficulties='1,2,8,23'` filter is therefore *not* excluding them. The client half agrees: the
client's own target GUID is `Creature-0-1-1594-0-137716-…`, `.npc info` returned full creature data at
two positions ~100 s apart (the creature wanders), and the model + green nameplate are visibly rendered.
That rules out both (a) "absent from the instance" and (b) "present but not renderable/selectable": the
answer is **(none of a/b/c — they are present, rendered and selectable)**. The earlier empty frames are
explained by the observation point: guid 70033281's row (`593.956 -3581.68 0.984246`) is byte-identical
to the `.go xyz` used, so the creature sat inside the character's own model / behind the camera, and it
wanders up to 10 yd from there. The one real defect this run found is in the *evidence*, not the port:
`Chana` (the DK) is the wrong character for a map-1594 capture — any future Phase-B run on a DK
starting-zone character measures Acherus.

## Captures

| file | what |
|---|---|
| `01-spawnpoint-map1594-ray.png` | at the spawn point, client area `Platinum Sands`, map 1594 |
| `02-list-creature-137716-live-and-control-239630.png` | `.list creature 137716 10` (live form) + `.list creature 239630 5` (DB-row control) |
| `03-offset-10yd-604-3573.png` | ≈11 yd off the spawn point |
| `04-npcinfo-and-client-target-guid.png` | `.npc info` tail + client `TARGETGUID`/`NAME` |
| `05-creature-rendered-nameplate.png` | 7 yd: creature model + green nameplate + `40 Bottom Feeder` target frame |
| `06-control-chana-go-reverted-ebon-hold.png` | the DK `Chana` after `.go … 1594` — still Acherus, the port's Phase-B room |
