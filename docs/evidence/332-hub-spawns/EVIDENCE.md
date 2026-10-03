# Item 332 — Silvermoon City hub spawns + functional content (slice `332-hub-spawns`)

Branch `slice/332-hub-spawns`, one world migration
`sql/updates/world/master/2026_10_02_05_world_silvermoon_hub_spawns.sql` (applied by the real
updater, `updates` row `RELEASED`).

## 1. Positions

Pin → world conversion is the pre-verified `DB2Manager::Zone2MapCoordinates` / UiMapAssignment 68573
recipe (`local://332-hub-spawns.md` §1), pin quantum ≈ 5.6 yd (Y) / 3.7 yd (X). z is the client-measured
floor from the item-332 probe slice (`trinitycore/docs/evidence/332-hub-floor-probe/EVIDENCE.md`,
`local://332-hub-floor-probe.md`); for 239630 the owner's own in-client `.gps` reading is used verbatim.

| guid | entry | name | x | y | z | areaId | subzone | PhaseId |
|---|---|---|---|---|---|---|---|---|
| 11800200 | 239630 | Innkeeper Jovia | 8459.59 | -4912.53 | **53.474922** | 16645 | Wayfarer's Rest | 0 |
| 11800201 | 247804 | Innkeeper Delaniel | 8609.26 | -5215.60 | 78.15481 | 16644 | Silvermoon City Inn | 0 |
| 11800202 | 239621 | Auctioneer Vynna | 8351.08 | -4766.60 | 73.08827 | 16079 | The Bazaar | 27731 |
| 11800203 | 239625 | Auctioneer Jenath | 8354.82 | -4772.22 | 72.057625 | 16079 | The Bazaar | 27731 |
| 11800204 | 239628 | Auctioneer Feynna | 8343.60 | -4760.99 | 72.05968 | 16079 | The Bazaar | 27731 |
| 11800205 | 243111 | Auctioneer Caidori | 8418.43 | -5238.05 | 64.77604 | 16084 | The Royal Exchange | 0 |
| 11800206 | 243113 | Auctioneer Ithillan | 8418.43 | -5226.83 | 64.77434 | 16084 | The Royal Exchange | 0 |
| 11800207 | 243114 | Auctioneer Tandron | 8418.43 | -5221.22 | 64.74633 | 16084 | The Royal Exchange | 0 |
| 11800208 | 239639 | Skymaster Skyles | 8440.88 | -4766.60 | 49.00751 | 16079 | The Bazaar | 27731 |
| 11800209 | 239664 | Ceera | 8553.13 | -4760.99 | 90.22427 | 16079 | The Bazaar | 27731 |
| 11800210 | 239673 | Magistrix Narinth | 8553.13 | -4811.50 | 45.546204 | 16079 | The Bazaar | 27731 |
| 11800211 | 240936 | Guard Captain Goldblade | 8459.59 | -5019.17 | 66.850464 | 15969 | (bare zone) | 0 |
| 11800212 | 261304 | Archmage Celindra | 8564.36 | -4817.12 | 71.762436 | 16082 | Murder Row | 0 |
| 11800213 | 248629 | General Amias Bellamy | 8594.29 | -4615.07 | 18.751549 | 16079 | The Bazaar | 27731 |
| 11800214 | 249174 | Sin'dorei Fruit Vendor | 8657.90 | -4654.35 | 18.752056 | 16079 | The Bazaar | 27731 |
| 11800215 | 251062 | Rugged Stablehand | 8268.76 | -4182.90 | 44.1 | 16088 | Falconwing Square | 0 |
| 11800216 | 264056 | Disguised Decor Duel Vendor | 8339.86 | -4216.58 | 61.41779 | 16088 | Falconwing Square | 0 |
| 11800217 | 235787 | Lor'themar Theron (Sanctum) | 8452.11 | -4609.45 | 48.25809 | 16333 | Sanctum of Light | 27428 |

**Variant choice (one row per entry):** 239630 / 248629 / 249174 / 251062 / 264056 all publish two (or
29) pin candidates. 248629 **pin 2** and 249174 **pin 2** are used because they land on the plaza level
**18.752**, the *same* level the four shipped Bazaar rows themselves use (18.7499) — pin 1 of 248629
landed at 39.715, i.e. on an upper surface. 251062's pins span x 8156.52–8381.02 / y −4098.72–−4267.09
(uiX 27.2–33.2, uiY 74.4–86.4); the mid pin (uiX 30.2, uiY 80.4) is used; it is the one roster pin the
previous probe slice did **not** measure, so its z was resolved live in this slice (below).
`orientation` is the owner's 1.630142 for 239630 and 0 for the rest — nothing measures NPC facing, and
orientation is cosmetic (documented, not invented data).

**z provenance / honesty note.** Only 239630's floor is confirmed by a *second* probe (the probe slice's
z=60 landing 53.527084, 0.05 yd from the owner's 53.474922) and for 248629/249174 by the shipped rows'
18.7499. The other rows carry the **topmost-surface** z the probe slice measured at z=100; the item
rule "probe once just below and take the lowest surface that answers" could not be re-run per column in
this slice (the client's chat-input path is broken — §5), so an NPC standing indoors may sit on its
building's roof rather than its interior floor. Flagged per NPC in §6.

251062's z: the console's own ground resolver, `.bots teleport Trailbot 8268.76 -4182.90` (map 0, z
omitted → `ChatHandler`/`ResolveGroundHeight` = `TerrainInfo::GetStaticHeight(..., MAX_HEIGHT)`),
reported `Bot 'Trailbot' teleported to (8268.8, -4182.9, 44.1) map 0` — authored as 44.1.

## 2. Apply proof

```
$ wow_sql_migration check --db world --tree stacks/active/332-hub-spawns/tree
world files=128 applied=127 pending=1 newest=2026_10_02_04_world_dberrors_residual_families.sql
verdict: ok
```
`wow_stack op=build sqlOnly=true` → worldserver restart → the updater log line:
```
>> Applying update "2026_10_02_05_world_silvermoon_hub_spawns.sql" 'CE3FCB8'...
```
(read back: `SELECT name,state FROM updates ...` → `2026_10_02_05_world_silvermoon_hub_spawns.sql RELEASED`;
the first attempt failed with `Column count doesn't match value count at row 16` — the 251062 row was
one value short (missing `orientation`); fixed and re-applied, and the second boot was clean).

## 3. Counts before → after

| query | before | after |
|---|---|---|
| `creature WHERE zoneId=15969` | 7 | **25** |
| new rows `guid BETWEEN 11800200 AND 11800217` | 0 | 18 |
| `creature_template_gossip` for the 8 hub menus | 0 | 8 |
| `gossip_menu_option` for the 8 hub menus | 0 | 12 |
| `npc_text` 237343/237567/237865 | 0 | 3 |
| `npc_vendor WHERE entry=239630` | 0 | 11 |
| the 18 templates' `npcflag` non-zero | 0 of 18 | 16 of 18 (see §6) |

## 4. Flags by role (core enum names, `UnitDefines.h:319-351`)

| entry | role | npcflag | enum expression |
|---|---|---|---|
| 239630 | innkeeper + vendor | 65665 | GOSSIP \| VENDOR \| INNKEEPER |
| 247804 | innkeeper | 65537 | GOSSIP \| INNKEEPER |
| 239621/239625/239628/243111/243113/243114 | auctioneer | 2097152 | AUCTIONEER |
| 239639 | flight master | 8193 | GOSSIP \| FLIGHTMASTER |
| 239664 | banker | 131073 | GOSSIP \| BANKER |
| 239673 / 261304 | portal trainer | 1 | GOSSIP |
| 240936 | guard captain | 1 | GOSSIP |
| 248629 | general (hub gossip) | 1 | GOSSIP |
| 251062 | stable master | 4194304 | STABLEMASTER (+ `subname` 'Stable Master') |
| 235787 | Regent Lord | 3 | GOSSIP \| QUESTGIVER (already shipped) |

`subname` was added only where it was NULL and the role is not already the name: 251062 → 'Stable
Master'. The auction row's names already begin "Auctioneer …", so no `subname` was added there.

## 5. Content mined (verbatim) and source

Source: `third-party-cores/stefalwow/sql/custom/world/Misc/2026_06_26_01_custom_sniffs.sql`
(build 66263), cross-checked against
`third-party-cores/stefalwow/sql/custom/world/TextsGossipStrings/0000_00_00_*.sql`.

* `creature_template_gossip` lines 97-109: 239630→38471, 239639→38475, 261304→42681, 239673→38477,
  239664→38476, 248629→40066, 240936→38604, 235787→38452.
* `gossip_menu` lines 127-133: 38471→8618, 38475→7778, 42681→30684, 38477→5879, 38476→9564; and the
  later `REPLACE` block lines 1259-1276 for the three new hub texts (40066→237567, 38604→237343,
  38452→237865).
* `npc_text` lines 1262-1268: 237343 (BroadcastTextId0 285778, Goldblade), 237567 (294564, Bellamy),
  237865 (283845, Lor'themar). 8618/7778/30684/5879/9564 **already ship** in this world DB, so they are
  not re-authored.
* `gossip_menu_option` lines 135-152: the 12 rows for menus 38452/38471/38475/38476/38477/38604/40066
  (option 38471/132667/1 = "Let me browse your goods.", 38471/132668/0 = "Bind your hearthstone to this
  inn." with GossipNpcOptionID 58723, 38475/132675/0 = "Show me where I can fly.", 38476/132677/0 =
  "I would like to check my deposit box."). Menus 38691/38943/38820 belong to 237278/237255/242381,
  which are **not** in the 18-item roster.
* `npc_vendor` lines 112-124: 11 rows for 239630 — slots 1-11 = items **260254, 260255, 260258, 260259,
  260256, 260257, 260260, 260261, 260262, 260263, 260264**.

**Owner's wowhead reference.** The owner cited `wowhead.com/npc=17630/innkeeper-jovia`, then corrected it
to `npc=239630`. Both pages are JS-rendered: the static HTML carries no item list (the reader returned
only name/subname/"found in Silvermoon City"; the correction message adds that `curl` from this host gets
an empty reply, so the Sells tab cannot be read here). The sniff rows above are from the same retail
lineage and are therefore used; the wowhead pages remain the owner-supplied cross-check. All eleven item
ids were verified to exist in the client's `ItemSparse` (`wow_db2 item <id>`, ExpansionID 11 = Midnight):

| item | name | ilvl | BuyPrice |
|---|---|---|---|
| 260254 | Kale'thas Sunsalad | 80 | 45000 |
| 260255 | Managi Roll | 80 | 45000 |
| 260256 | Luxurious Omelette | 85 | 45000 |
| 260257 | Ghostlands Pepper | 85 | 45000 |
| 260258 | Purified Cordial | 80 | 35000 |
| 260259 | Everspring Water | 80 | 35000 |
| 260260 | Springrunner Sparkling | 85 | 35000 |
| 260261 | Bloom Nectar | 85 | 35000 |
| 260262 | Fairbreeze Feast | 90 | 37500 |
| 260263 | Silvermoon Soiree Spread | 90 | 37500 |
| 260264 | Quel'Danas Rations | 90 | 37500 |

Quest lead (not authored, per the owner): wowhead lists Innkeeper Jovia as an objective of "Paved in
Ash"; the same sniff file carries quest rows for 235787 (86734/86735/86737), 237277, 237278, 236779 —
outside this slice's scope (spawns + services), so no quest row was authored.

## 6. What was NOT authored, per NPC, and why

| entry | not authored | why |
|---|---|---|
| 247804 | vendor item list | no source ships one; `INNKEEPER` (hearth) still works, so the flag is set and the vendor window is not opened empty |
| 239621/239625/239628/243111/243113/243114 | any gossip | AUCTIONEER is a self-contained service (right-click opens the AH); no menu exists in any core for them |
| 239639 | taxi / flight-path network | TrinityCore's flight graph is client DB2 (`TaxiPath`/`TaxiPathNode`), not world SQL; the gossip option "Show me where I can fly." is authored, the network is not |
| 239673 / 261304 | portal spell/gossip option | no portal option exists for menus 38477/42681 in any core; the menu text is authored, the teleport service cannot be |
| 239664 | guild-bank flag | the sniff only proves the personal bank ("check my deposit box."); guild banking was not evidenced, so `GUILD_BANKER` was left off |
| 240936 | guard directions script | TrinityCore guards need `ScriptName` (`npc_guard`); inventing one is out of scope — gossip menu 38604 is authored |
| 248629 | quest/questgiver flag | the sniff gives him gossip, not a quest relation |
| 249174 / 264056 | vendor item list (so `npcflag` left 0) | "Sin'dorei Fruit Vendor" and "Disguised Decor Duel Vendor" have no `npc_vendor` rows in any third-party core and no wowhead-readable Sells tab; a VENDOR flag with an empty list would ship a broken window, so the service is reported, not faked. They spawn as named NPCs. |
| 251062 | stable-slot data | stable slots are core-generic once `STABLEMASTER` is set, so the flag is set and no data is needed |

## 7. Live-world proof (spawns load) and the client-proof blocker

`.bots teleport <bot> creature <entry>` resolves through the world's own spawn list, so its report is
proof the row is loaded (console, this slice's stack):

```
.bots teleport Trailbot creature 239630
Bot 'Trailbot' teleported to (8459.6, -4912.5, 53.5) map 0
Bot 'Trailbot' teleported from (8268.8, -4182.9) map 0 to (8459.6, -4912.5, 53.5) map 0 (creature entry 239630 (spawn 11800200)).
.bots teleport Trailbot creature 239628
Bot 'Trailbot' teleported to (8343.6, -4761.0, 72.1) map 0 (creature entry 239628 (spawn 11800204)).
.bots teleport Trailbot creature 243111
Bot 'Trailbot' teleported to (8418.4, -5238.0, 64.8) map 0 (creature entry 243111 (spawn 11800205)).
```
239630 lands exactly on the owner's reading (8459.6, −4912.5, 53.5); the Bazaar auctioneer and the
Royal Exchange auctioneer land on their authored pins. Three districts, three spawns.

**Blocker (reported, not worked around): the required `/target Innkeeper Jovia` + `.npc info` screenshot
proofs could not be taken.** The client's chat input is broken in this image: `./client.sh 332-hub-spawns
type "<cmd>"` and batched `type` calls both put **garbled** text into the chat. One batched run produced
a single say line reading `01:54 [Amelia] says: .....gggggoooo xxxxxn yyyyy 8888346335150414893 08264`
(keystrokes interleaved/repeated), and the GM character never moved: after ~20 `.go xyz` attempts and
`saveall`, `characters.position` for guid 2 was still Stockade `(65.11, 0.84, −22.42)` map 34 — i.e. no
command executed. Driving `keyinject` sequentially through `client.sh exec` produced no movement either.
So no chat-command selector (LFG, `.gps`, `/target`, `.npc info`) is reachable from here, and no
screenshot evidence could be produced. The `.gps`-style **floor re-probe for the 17 non-Jovia columns**
is blocked by the same defect, which is why §1 carries the topmost-surface z values with the caveat.

`DBErrors.log`: **0** lines naming `118002*`, `silvermoon_hub`, or any of the 18 entries (grep over the
file). No new error class appeared after the apply.

## 8. Phase note (parent guidance)

The shipped Bazaar rows carry `PhaseId 27731` and the Sanctum Lor'themar row `27428`; `phase_area` has
exactly two Silvermoon rows — `15969 → 27428` ("Lor'themar Theron at the Sanctum of Light") and
`16079 → 27731` ("Cosmetic: See Liadrin, Turalyon & Theron in The Bazaar"). The new rows mirror the
shipped sibling for their district (16079 → 27731, 235787 → 27428) and use 0 elsewhere. Which player
phase actually *sees* a row could not be measured (the client proof is blocked), so the phase set is
mirrored, not proven. `unit_flags/2/3` were checked: only 235787 carries them (256/18432 — the
untargetable Sanctum variant), so a `/target` proof on it would be impossible by design; it is not
among the proof targets.
