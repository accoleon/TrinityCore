# Item 332(d) - Silvermoon City mailboxes (gameobject entry 32349)

The migration `sql/updates/world/master/2026_10_08_10_world_silvermoon_mailboxes.sql` spawns the 24
retail mailboxes (entry 32349, "Mailbox", `gameobject_template` type 19 = MAIL, displayId 1947) at
the 24 wowhead pins for the zone (map 0, zone 15969). The roster, the source and the calibrated
pin->world transform are in `local://332-mailbox-pins.md`; this file carries what the running stack
and the real client said about them. Raw windows are archived outside the tree - see
`RAW-WINDOWS.md`.

## The `(guid, x, y, z)` resolution table

z is not in the source. It was resolved by the server's own static-height path - one batched console
run of `.bots teleport Trailbot <x> <y>` after the bot was parked on map 0 (the command's argument
order is `x y [z] [map]`, so a bare `x y` is the form that resolves ground; passing `0` as the third
argument is parsed as **z**, not map). The bot is `Trailbot`; `map 0` in every reply.

| pin | guid | x | y | z (resolved) | console reply |
|---|---|---|---|---|---|
| 0 | 11800100 | 8517.59 | -4138.00 | 19.0 | `Bot 'Trailbot' is parked; position (8517.6, -4138.0, 19.0) map 0 written for its next login` |
| 1 | 11800101 | 8266.90 | -4297.96 | 10.5 | `... (8266.9, -4298.0, 10.5) map 0 ...` |
| 2 | 11800102 | 8270.64 | -4300.77 | 9.5 | `... (8270.6, -4300.8, 9.5) map 0 ...` |
| 3 | 11800103 | 8270.64 | -4303.57 | 6.3 | `... (8270.6, -4303.6, 6.3) map 0 ...` |
| 4 | 11800104 | 8717.77 | -4601.03 | 18.8 | `... (8717.8, -4601.0, 18.8) map 0 ...` |
| 5 | 11800105 | 8714.02 | -4601.03 | 18.8 | `... (8714.0, -4601.0, 18.8) map 0 ...` |
| 6 | 11800106 | 8777.63 | -4679.61 | 23.4 | `... (8777.6, -4679.6, 23.4) map 0 ...` |
| 7 | 11800107 | 8540.04 | -4721.70 | 18.7 | `... (8540.0, -4721.7, 18.7) map 0 ...` |
| 8 | 11800108 | 8362.31 | -4721.70 | 18.8 | `... (8362.3, -4721.7, 18.8) map 0 ...` |
| 9 | 11800109 | 8360.44 | -4721.70 | 18.8 | `... (8360.4, -4721.7, 18.8) map 0 ...` |
| 10 | 11800110 | 8538.17 | -4724.51 | 18.7 | `... (8538.2, -4724.5, 18.7) map 0 ...` |
| 11 | 11800111 | 8362.31 | -4727.32 | 18.8 | `... (8362.3, -4727.3, 18.8) map 0 ...` |
| 12 | 11800112 | 8360.44 | -4727.32 | 18.8 | `... (8360.4, -4727.3, 18.8) map 0 ...` |
| 13 | 11800113 | 8627.97 | -4817.12 | 18.7 | `... (8628.0, -4817.1, 18.7) map 0 ...` |
| 14 | 11800114 | 8448.37 | -4876.05 | 44.5 | `... (8448.4, -4876.0, 44.5) map 0 ...` |
| 15 | 11800115 | 8467.07 | -4946.20 | 62.0 | `... (8467.1, -4946.2, 62.0) map 0 ...` |
| 16 | 11800116 | 8467.07 | -4949.01 | 62.0 | `... (8467.1, -4949.0, 62.0) map 0 ...` |
| 17 | 11800117 | 8455.85 | -5209.99 | 62.0 | `... (8455.8, -5210.0, 62.0) map 0 ...` |
| 18 | 11800118 | 8453.98 | -5212.80 | 62.0 | `... (8454.0, -5212.8, 62.0) map 0 ...` |
| 19 | 11800119 | 8588.68 | -5243.67 | 62.0 | `... (8588.7, -5243.7, 62.0) map 0 ...` |
| 20 | 11800120 | 8584.94 | -5246.47 | 62.0 | `... (8584.9, -5246.5, 62.0) map 0 ...` |
| 21 | 11800121 | 8240.70 | -5280.15 | 64.6 | `... (8240.7, -5280.1, 64.6) map 0 ...` |
| 22 | 11800122 | 8543.78 | -5347.50 | 62.0 | `... (8543.8, -5347.5, 62.0) map 0 ...` |
| 23 | 11800123 | 8384.76 | -5364.33 | 75.2 | `... (8384.8, -5364.3, 75.2) map 0 ...` |

**Note on the 62.0 plateau (pins 15-20 and 22, and 23 = 75.2).** `GetStaticHeight(..., MAX_HEIGHT)`
returns the *topmost* surface, so a flat 62.0 over ~250 yd (x 8454-8589, y -4946..-5347) is either a
real terrace of the Midnight hub or a canopy over the street - the resolver cannot tell them apart,
and the note this task was written from says to report a suspected roof verbatim rather than hide it.
The shipped hub spawns there are at z 64.8/66.9/78.2 (auctioneers, Goldblade, Delaniel), so 62.0 is
neighbouring-geometry-plausible and was kept as resolved. Pin 7's 18.7 was confirmed independently:
the character stood there and `.gps` settled to Z 18.670195 (log line below).

## T1 - spawn + apply (PASS)

* `>> Applying update "2026_10_08_10_world_silvermoon_mailboxes.sql" '859A8E6'...` (Server.log)
* `wow-sql-migration check --db world --tree ...` -> `world files=188 applied=187 pending=1
  newest=2026_10_08_08_world_six_maps_entry_content.sql` / `verdict: ok` before the build, and
  `pending=0` after.
* DB read-back: `SELECT COUNT(*),MIN(guid),MAX(guid) FROM gameobject WHERE guid BETWEEN 11800100 AND
  11800123` -> `24 | 11800100 | 11800123`; `SELECT COUNT(*) FROM gameobject WHERE zoneId=15969` -> 24.
* Loader: `>> Loaded 103970 gameobjects in 304 ms` (`SELECT COUNT(*) FROM gameobject` = 104001; the
  loader skips the non-loadable tail, so the delta is read off the guid range, not the two totals).
* Error families: `grep -cE '118001(0[0-9]|1[0-9]|2[0-3])'` = **0** in both `Server.log` and
  `DBErrors.log`; `grep -c 'has no display' DBErrors.log` = **0** (displayId 1947 -> FileDataID 199993
  resolves). The one `32349` hit in Server.log is creature entry `232349`, a false positive.

## T2 - the client proof (PASS: the frame opened from our mailbox and one real mail was sent)

What the running client confirmed at pin 7 (The Bazaar), with the character (Rayna, guid 8, parked
on map 0 by a characters-row UPDATE so she does not have to cross-map - see the note below):

* `.gobject near 15` -> `Found nearby gameobjects (distance 15.000000): 2` listing
  `GUID 11800107 Entry: 32349 (Mailbox) ... dist: 0.55` and `GUID 11800110 Entry: 32349 (Mailbox)`.
* `.gobject info` -> `GUID: 11800107 (11800107), id: 32349` / `Position X: 8540.039551 Y: -4721.699707
  Z: 18.719999 MapId: 0` / `Orientation: 0.000000 ... spawnDifficulties: 0, phaseUseFlags: 0,
  PhaseId: 0, PhaseGroup: 0`.
* `.gps` after standing there: `X: 8540.04 Y: -4721.7 Z: 18.670195 Map: 0 (Eastern Kingdoms)
  Area: 16079 (The Bazaar) Zone: Silvermoon City` - the resolved z 18.7 is the floor.
* The mailbox **models are standing on the plaza floor** (01/05) and the addon mailbox locator
  (`/wth mail scan on` + a cursor sweep + `/wth mail where`, item 347's `Modules/Mail.lua`) records
  `tip="Mailbox" mailbox=true` on them, i.e. the client names them Mailbox (04).

**How the mailbox actually opens (the first attempt's "engine cause" was WRONG and is retracted).**
Nothing in the engine blocks a new type-19 row. A mailbox is opened by the *client*: it opens the
Inbox and then asks the server for the list, and the server validates in `MailHandler.cpp`'s
`CanOpenMailBox` -> `GetGameObjectIfCanInteractWith(guid, GAMEOBJECT_TYPE_MAILBOX)`.
`GameObject::Use` has no `GAMEOBJECT_TYPE_MAILBOX` case, and `WorldSession::SendShowMailBox` is
reachable only from `.mailbox` (`scripts/Commands/cs_misc.cpp:2541`, with the *player's* guid) - but
that is equally true of the shipped row that opens fine, so it decides nothing here. The consequence
for the oracle is the opposite of "the engine can't": **`.gobject activate <mailbox>` can never open
a mailbox** (it drives the door/button path), so it is not a valid oracle for this spawn family.

**The recipe that works** (and the one that failed): park the character at item 347's *measured*
geometry - ~2.4 yd from the mailbox on its +x side, orientation **4.537** - then `click @news-close`
(646,541; a fresh client draws the What's New panel over the model) and click the mailbox **twice**
(a click is a request; 1 in 3-5 is swallowed). Aiming at the addon locator's `tip="Mailbox"` pixel
from an arbitrary camera angle, clicking once, or clicking on the model's plinth are the things that
did *not* work.

From pin 7 (guid 11800107) with Rayna at `8542.44, -4721.30, 18.8, o 4.537`:

* `click 772 372 left` twice -> **the Inbox frame opened on OUR spawn** (11) - the same pixel the
  shipped row 218032 opens on, because the relative geometry is the same.
* The Send Mail tab was filled through the recorded spots - `click @mail-tab-send` (132,519),
  `click @mail-to` (150,148), `key C h a n a`, `click @mail-subject` (202,169),
  `key s l m p i n 7` (12) - and `click @mail-send` (212,492) sent it.
* The server is the verdict: `SELECT COUNT(*) AS sent FROM mail WHERE subject='slmpin7'` -> **1** with
  `id 64 | sender 8 | receiver 1 | subject slmpin7 | has_items 0`, and Rayna's money
  `100000 -> 99970` (the 30 c postage). Frame and empty form after the send are 13.

The shipped row `guid 218032` (same entry 32349, at -4845.78,-879.3,501.614) is still the control
that isolated the recipe from the engine: it opened on the same `click 772 372` after that geometry
(07), and it opens on one click because its camera/view happened to put the model under that pixel.

## The z 62.0 plateau is real terrain (spot-check, pin 17)

`.go xyz 8455.85 -5209.99 100 0` -> `.gps` reports `GroundZ: 62.012444 FloorZ: 64.308792` (17), and
`.go xyz 8455.85 -5209.99 55 0` -> `.gps` still reports `GroundZ: 62.012444`, now with
`FloorZ: -200000.000000` (18, i.e. no collision at that point, the character resting on terrain).
`GroundZ` ~62.01 is the map's own static height at that (x,y), so 62.0 is the walkable surface and
the row is correct - not a canopy over the street. (The topmost-surface caveat still applies to how
the value was *derived*; this probe is what confirms the derived value is the ground.)

## Client-driving notes worth keeping

* `.go xyz <x> <y> [z] [id] [o]` - the 4th argument is the **map id** (`cs_go.cpp:HandleGoXYZCommand`),
  and cross-map teleports are refused for the template client's default character **Chana**, a level-9
  **Death Knight** sitting in the Ebon Hold intro (server map **609**; `.gps` prints its own map id 1,
  which is not the server map). The client always logs the last-played character, so a click on
  `@char-list-rayna` (spots.txt, 1056x300) is required to get Rayna (a normal map-0 character), and
  the parked position was written with SQL while she was offline (the `mail-send.test` pattern).
* The launch option that matters here: `--no-harness` **parks every addon** (`Interface/AddOns` is
  emptied into `AddOns.disabled`), which disables `WowTestHarness` itself - so `/wth ...` and
  `client.sh ... addon dump` do not work in that mode. The harness must be on to use `/wth mail`.

## T3 - the taxi arm at Skymaster Skyles (PASS - and the text-only first talk is retail behaviour)

Done at guid 11800208, spawn 8440.88 -4766.60 49.00751, from `.go xyz 8444.0 -4766.60 50.5 0
4.712389` with a right click on his model.

**First talk: the menu is text-only by design.** The frame draws verbatim
`Where would you like to fly?` and nothing but a `Goodbye` button (14). That is not a client
rendering gap and not a data gap: `Player::PrepareGossipMenu`
(`Entities/Player/Player.cpp:14176`) does, for the taxi option,

```
case GossipOptionNpc::Taxinode:
    if (GetSession()->SendLearnNewTaxiNode(creature))
        return;                       // abandons the whole menu, text only
```

and `WorldSession::SendLearnNewTaxiNode` (`Handlers/TaxiHandler.cpp:131`) returns **true** when the
node is *newly* learned (`m_taxi.SetTaximaskNode(curloc)` true; it also sends `SMSG_NEW_TAXI_PATH` +
`TAXI_STATUS_LEARNED`) and false once the player already knows it. So the first talk with a flight
master teaches the node and shows the text alone - exactly what 14 shows.

**Second talk: the options appear (15)** - `Show me where I can fly.` (winged taxi icon) and
`Lor'themar has requested that we be allowed to use your dragonhawks for travel.` Both rendering is
itself the proof that the node is now in the mask (the code above `return`s before the option is
added when the node is new). The underlying rows are the authored ones:
`creature_template_gossip` 239639 -> `MenuID 38475`, `gossip_menu` 38475 -> `TextID 7778`,
`gossip_menu_option` 38475 = `OptionID 0, OptionNpc 2, OptionText 'Show me where I can fly.'` +
`OptionID 1, OptionNpc 0, OptionText 'Lor'themar has requested...'`; `OptionNpc 2` is
`GossipOptionNpc::Taxinode` (`GossipDef.h`). The learned node lands in the mask: the character's and
the warband's `taximask` byte 391 is `4` = node **3130** (`SUBSTRING_INDEX(SUBSTRING_INDEX(taximask,'
',392),' ',-1)` = 4 for both `characters.guid=8` and `warband_taxi_mask.battlenetAccountId=1`), i.e.
`GetNearestTaxiNode` picked the node nearest his spawn and it is now set.

**Clicking `Show me where I can fly.` opened the Flight Map** (16) - `Flight Map / Eastern
Kingdoms` with the reachable nodes drawn on the Quel'Thalas/Lordaeron side. T3's arm closes.

## T4 - the Mage portal-trainer arm (not attempted: the clock)

The prerequisite is now satisfied - `slice/slice-332-portal-trainers` is integrated into `bots`
(tip `3c6c861ce1f6`), this worktree was rebased onto it, and the boot ledger now carries
`2026_10_08_09_world_silvermoon_portal_trainers.sql` alongside our `..._10_...`. The arm itself
(`Everard`, level-42 Mage on game account 7 -> a client session as him -> Magistrix Narinth 239673 at
8553.13 -4811.50 45.546204 -> `Please teach me.` -> read the trainer frame's rows) was not run: it
needs a second character pick on the Warband list plus its own session, and the T1/T2/T3 work above
ran to the wall clock first. Left open, not claimed.
