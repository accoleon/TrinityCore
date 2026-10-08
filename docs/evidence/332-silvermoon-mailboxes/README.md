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

## T2 - the client proof (PARTIAL: the spawn is there, opening the frame from it did not land)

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

**What did not land: the mail frame never opened from one of OUR spawns.** Neither
`.gobject activate 11800107` (twice, each answered `Object activated!`) nor real left- and right-
clicks on the model pixels the locator named (`click 320 349`, `click 330 291`, `click 498 363`;
each a lone click and a doubled click; the news panel closed first) produced the frame (08). The
verdicts that bound this:

* This tree's `GameObject::Use` has **no `GAMEOBJECT_TYPE_MAILBOX` case** - the whole `src/` calls
  `WorldSession::SendShowMailBox` only from `.mailbox` (`scripts/Commands/cs_misc.cpp:2541`, with the
  *player's* guid). So `.gobject activate` on a type-19 object runs `Use`'s `default:` and the server
  never sends the client the mailbox interaction. (`GameObject.cpp` `case GAMEOBJECT_TYPE_MAILBOX`
  appears once, in `GetInteractionDistance`.)
* `.mailbox` (which does send it, with the player guid) also did not open the frame in this client.
* The *entry* is nevertheless fine: clicking the **shipped** row `guid 218032` (also entry 32349, the
  Elwynn/Teldrassil mailbox at -4845.78,-879.3,501.614) with one real left click **opened the Inbox
  frame** (07). So entry 32349 / displayId 1947 does open in this client build; the open through our
  new spawns was not reproduced before the slice's wall clock ran out.

Because the frame never opened from our gameobjects, no mail was sent from them (T2's
`wait-db ... subject=...` arm was not reachable). This is left open, not papered over.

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

## T3 - the taxi arm at Skymaster Skyles (FINDING: the gossip opens, its options do not render)

Done at guid 11800208, spawn 8440.88 -4766.60 49.00751. The character walked up to him
(`.go xyz 8444.0 -4766.60 50.5 0 4.712389`) and right-clicked his model. The gossip frame opened
(09/10) and its own drawn text is verbatim:

```
Where would you like to fly?
```

with a single `Goodbye` button - **the option list is empty**, so the flight map never opened and
`Show me where I can fly.` could not be clicked (a later left click at the option row's position,
(330,380), did nothing).

This is not a data gap on our side: the slice's live world DB has the menu and both options -
`creature_template_gossip` 239639 -> `MenuID 38475`; `gossip_menu` 38475 -> `TextID 7778`;
`gossip_menu_option` 38475 has `OptionID 0, OptionNpc 2, OptionText 'Show me where I can fly.',
GossipNpcOptionID NULL` and `OptionID 1, OptionNpc 0, OptionText 'Lor'themar has requested that we
be allowed to use your drag...'`. `OptionNpc 2` is `GossipOptionNpc::Taxinode` in this tree
(`GossipDef.h`), i.e. the authored taxi option is the right kind. The server logs nothing about it
(no gossip/taxi/Skyles line in `Server.log` beyond the boot's `>> Loaded 9792 gossip_menu_option
entries`), so what is left is client-side: this 12.1.0.69933 client draws the gossip *text* but no
option rows at all - not even the `None`-type Lor'themar line, which cannot be a taxi-availability
filter. Reported, not worked around.

## T4 - the Mage portal-trainer arm (not attemptable, one line)

Dropped: this slice's tree does not carry the concurrent `slice-332-portal-trainers` migration
(`wow-sql-migration check --tree stacks/active/slice-332-mailboxes/tree` reports the newest world
migration as `2026_10_08_08_world_six_maps_entry_content.sql`, with no `..._09_...portal_trainers`
file), and cherry-picking that branch is out of scope.
