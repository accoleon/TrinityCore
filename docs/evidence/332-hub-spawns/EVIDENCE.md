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
the phase set is mirrored, not proven. `unit_flags/2/3` were checked: only 235787 carries them (256/18432 — the
untargetable Sanctum variant), so a `/target` proof on it would be impossible by design; it is not
among the proof targets.

## 9. Headless-client input path + floor re-probe (2026-10-02, slice `hub-probe`, branch `slice/332-hub-spawns-b`)

Stack `hub-probe` (`op=new … withClient=true from=slice/332-hub-spawns`, parent worktree tip `f2118c6a27`);
bots 2/2, client `Amelia` (account 1, `account_access.SecurityLevel 3`) in world. **The migration is
unchanged** (§9.7); the images live in `docs/evidence/332-hub-spawns/probe-b/`.

### 9.1 The input path works on a fresh client — oracle sequence (a)–(e), all green

Inside the client container (`docker exec -i -e HOME=/state/home -e XDG_RUNTIME_DIR=/state/xdg
-e WAYLAND_DISPLAY=wayland-1 wow-hub-probe-client …`, `SWAYSOCK` discovered as `sway_cx` does):

```
--- get_seats ---
[{"name":"seat0","capabilities":2,"focus":5,"devices":[{"identifier":"0:0:wlr_virtual_keyboard_v1",
  "name":"wlr_virtual_keyboard_v1","type":"keyboard","repeat_delay":600,"repeat_rate":25,
  "xkb_layout_names":["English (US)"],"xkb_active_layout_index":0,"xkb_active_layout_name":"English (US)"}]}]
--- get_inputs ---
[{"identifier":"0:0:wlr_virtual_keyboard_v1","name":"wlr_virtual_keyboard_v1","type":"keyboard", …}]
--- fuser ---  Specified filename /dev/input/event* does not exist.   fuser_exit=1   (empty, as documented)
--- pgrep ---  85 client-inputd   pgrep_exit=0
--- inputd.log ---  ready
```

`./client.sh hub-probe status`: `seat : … "capabilities":2 … wlr_virtual_keyboard_v1` ·
`inputs : 1 device(s) - no /dev/input; client-inputd holds the keyboard capability` ·
`inputd : ready  1280x720` · `processes: Wow.exe client-inputd sway swaybg wineserver`.

Typing proven with a known string: `type "/s hubprobe"` → shot `20261002-190744-hubprobe.png` shows
`02:07 [Amelia] says: hubprobe`. A server command executes end to end: `type ".gps"` → the client's own
answer (crop `probe-b/02-gps-dot-at-restockade.jpg`):

```
You are indoors.
Map: 34 (Stormwind Stockade) Zone: 717 (The Stockade) Area: 717 (The Stockade)
X: 66.839500 Y: 0.820416 Z: -23.063246 Orientation: 6.271404
grid[32,32]cell[1,0]InstanceID: 1
```

`read` also decoded once `addon install` + `/reload` re-loaded WowTestHarness:
`{"version": 1, "sequence": 26, "checksum_ok": true, "field_count": 24, "fields": {"health_max": 3280,
"power_max": 1605, "aura_count": 2, "bag_free": 155, "bag_items": 13, "lfg_state": 3,
"lfg_role_queued": 4, "lfg_role_drawn": 2}}`.
**Correction:** the brief's `type "/gps"` is the wrong verb — `/gps` is a client slash command this build
does not have (it answers `Type /help for a listing of a few commands.`); the core's command is the chat
message **`.gps`**. And `read` cannot be the position oracle in this build: the encoder drops *secret*
values, so `x`/`y`/`z` and `health`/`power` are absent from the 24-field bar — positions come from `.gps`.

### 9.2 The documented failure mode did **not** reproduce, and `restart` was not its remedy

Induced directly (the previous slice's containers were reaped, so this is the strongest statement
available):

```
docker exec wow-hub-probe-client pkill -9 -x client-inputd ; sleep 1
--- seats after kill ---  [{"name":"seat0","capabilities":0,"focus":5,"devices":[]}]
--- inputs ---            []
--- pgrep ---             85 [client-inputd] <defunct>   pgrep_exit=0
=== client.sh key Return (guard) ===  injected / sent (evdev keycodes through keyinject): Return   exit=0
docker exec … keyinject key k:28 sleep 600 type "/s ghostprobe" sleep 250 key k:28   → injected
```

The injected text **landed**: `02:09 [Amelia] says: ghostprobe` (`probe-b/03-ghostprobe-after-holder-kill.jpg`).
So with the holder dead and the seat reading `capabilities 0 / devices []`, a *per-invocation* `keyinject`
re-created a virtual keyboard and **wine bound it and delivered the keys** — i.e.
`docs/client-input-isolation.md`'s rule ("no capability … **restart the client** — sending more keys
cannot recover it") **did not hold as measured here**. That is a documentation defect, not a client one.
Second measured defect: `inputd_ready()` is `pgrep -x client-inputd`, which still matches the SIGKILLed
**zombie** (`85 [client-inputd] <defunct>`) — so `client.sh`'s guard does not fire in the very state it
was written for.

The documented remedy was still run to get back to the documented state:
`./client.sh hub-probe restart` → `seat: "capabilities":2 … wlr_virtual_keyboard_v1` · `inputs: 1
device(s)` · `inputd: ready` · `processes: client-inputd sway swaybg`; then `launch --no-harness` +
`enter-world` → `in world: Amelia is online`.

### 9.3 The garbling was per-invocation ordering, then **UI keyboard focus**

Two `type` calls run **concurrently** (`( ./client.sh hub-probe type "/s alpha" & ./client.sh hub-probe
type "/s beta" & wait )` — the previous slice's "batched `type` calls") produced **no chat line at all**
(`probe-b/04-concurrent-type-no-chat.jpg`); the same two run sequentially both land. Two per-invocation
virtual keyboards interleave each other's open-chat `Return`, text and closing `Return`. The previous
reading (`.....gggggoooo xxxxxn yyyyy 8888346335150414893 08264`; held keys repeating at
`repeat_rate 25`) is that class: overlapping keyinject devices on one seat — **not** a missing capability.

The follow-on damage explains the rest of the previous slice's log: once a **UI panel takes keyboard
focus**, the next `type`'s opening `Return` no longer opens the chat box, the rest of the string is
delivered as *UI hotkeys*, and a letter opens a panel (`p` → Spellbook, which is what the probe crops
show) — from then on every typed command is a no-op ("~20 `.go xyz` attempts left the GM character in the
Stockade"). Recovery that worked: `./client.sh <slice> key Escape Escape Escape` before re-typing.

### 9.4 `.go xyz` from inside an instance: the 4th argument is the **map id**

`cs_go.cpp:376-401` — `HandleGoXYZCommand(handler, x, y, Optional<float> z, Optional<uint32> id,
Optional<float> o)`, `mapId = id.value_or(player->GetMapId())`. The probe character logs out in the
Stockade (**map 34**), so every `.go xyz <x> <y> <z>` without a map id is bounds-checked against the
Stockade (`LANG_INVALID_TARGET_COORD`) — a no-op. The working form is **`.go xyz <x> <y> <z> 0`**; with it
the same coordinate landed in Silvermoon immediately (`probe-b/05-gps-at-jovia-z54.jpg`). This supersedes
item 332's note "`.go xyz <x> <y>` (z omitted) is a no-op": the no-op is the missing **map id**.

### 9.5 Floor verdicts from live client readings — 2 of 18 measured, 16 not measurable

| guid | entry | asked z | landed Z | FloorZ | client area | verdict |
|---|---|---|---|---|---|---|
| 11800200 | 239630 Innkeeper Jovia | 53.6 | **53.474899** (o 1.630140) | 53.527210 | **16645 Wayfarer's Rest** | authored row exact: owner's spot reproduced to 0.0001 yd, z is on the floor, subzone = district |
| 11800200 | 239630 (second probe) | 54 | 53.528797 (o 0.000000) | 53.527210 | 16645 Wayfarer's Rest | same column, agrees |
| 11800201 | 247804 Innkeeper Delaniel | 78.15481 | 78.77040 (`characters` after `saveall`) | — | not read | landed 0.62 yd above the authored z — a real surface; roof-vs-floor unresolved (its `authored−4` probe never ran, §9.3) |

**Not measurable — 16 entries** (239621, 239625, 239628, 243111, 243113, 243114, 239639, 239664, 239673,
240936, 261304, 248629, 249174, 251062, 264056, 235787), blocked by §9.3: the 17-column walk was scripted
(34 `.go xyz … 0` + `.gps` pairs, each shot cropped) and it did execute teleports, but the chat box lost
keyboard focus to the Spellbook panel after the first column, so only column 01 moved —
`characters.position` for guid 2 after a final `saveall` is still `(8607.27, -5215.60, 78.7704)` map 0.
No z was guessed and none written; for these 16 the topmost-surface z stands unverified, as §1 already flags.

### 9.6 Client proofs — 1 of 4

* **Innkeeper Jovia (239630) — done.** `key Escape Escape Escape` → `type ".go xyz 8459.59 -4912.53 53.6 0"`
  → `type "/target Innkeeper Jovia"` → `type ".npc info"` → `type ".gps"`; shot
  `20261002-191715-prova-jovia.png`, crop `probe-b/01-prova-jovia-gps-npcinfo.jpg`. Client's answers,
  verbatim: `.gps` → `X: 8459.592773 Y: -4912.529785 Z: 53.474899 Orientation: 1.630140` ·
  `Map: 0 (Eastern Kingdoms) Zone: 15969 (Silvermoon City) Area: 16645 (Wayfarer's Rest)` ·
  `FloorZ: 53.527210`; `.npc info` → `is Innkeeper (0x10000)` (the authored
  `npcflag=65665 = GOSSIP|VENDOR|INNKEEPER`). The frame shows the Wayfarer's Rest interior (banners) there.
* **Bazaar vendor / Royal Exchange auctioneer / another district — not taken** (same blocker + cap).
  `DBErrors.log`: no line names `118002*`, `silvermoon_hub`, or any of the 18 entries.

### 9.7 Migration state at the time of the floor probe, and the phase measurement

`sql/updates/world/master/2026_10_02_05_world_silvermoon_hub_spawns.sql` **was** byte-identical to
`slice/332-hub-spawns` while the floor probe ran — the positions it carries are untouched; the phasing
change is §9.8 below. `world.updates` read back
`EA021A14532B83B6A2EEC96324E84F3E5CE319F3 … RELEASED` in this slice. 239630 keeps the owner's `.gps`
(8459.59, -4912.53, 53.474922, o 1.630142, areaId 16645), re-measured to 0.0001 yd. Correcting a z on this
evidence would have been a guess, so nothing was edited.

**Phase (parent's question):** `character_queststatus_rewarded` has **no row** for quest 88719 on `Amelia`
(guid 2) — *not rewarded*; at Jovia's spot the client reports `Phases: 27428 (Cosmetic - Lor'themar Theron
at the Sanctum of Light)`, i.e. the zone-wide `phase_area 15969 → 27428`. Whether the Bazaar rows
(PhaseId 27731) are visible in that state was **not settled** (the character could not be walked into area
16079 before the cap); the 16079 row's conditions are `47 88719 64 1` (quest **not** rewarded) plus
`47 26965 64 1`. The stefalwow sniff carries **no** Silvermoon `creature` rows (0 rows with zone 15969 in
its three `creature` inserts), so there is no retail phase authority to quote — PhaseIds left untouched.

### 9.8 Owner decision applied: `PhaseId 0` for every hub spawn (2026-10-03)

Owner, verbatim: *"Plain phase (PhaseId 0) - visible in both quest states"*. The 8 rows that carried
`PhaseId 27731` (11800202/11800203/11800204 Auctioneer Vynna/Jenath/Feynna, 11800208 Skymaster Skyles,
11800209 Ceera, 11800210 Magistrix Narinth, 11800213 General Amias Bellamy, 11800214 Sin'dorei Fruit
Vendor) are now `0`; the other 9 were already `0`; **235787 (Sanctum Lor'themar) keeps `27428`**,
mirroring shipped row 11000754. Reason: `phase_area` puts a player in `27731` only while quest **88719 is
NOT rewarded** (and only inside area 16079), so a post-quest character — the owner's case — sits in the
plain set and `PhaseShift::CanSee` intersects phase sets, hiding a 27731-only creature from it.
The measurement from §9.7 is the confirming evidence, not a gate. The shipped scene actors (Turalyon,
Lor'themar, the Generic Bunny) stay `27731`.

Re-applied through the **real updater** (`wow_stack op=build sqlOnly=true` → worldserver restart, `sql/`
is the container's read-only mount): the edited file is re-applied at boot and its hash changed —

```
before: EA021A14532B83B6A2EEC96324E84F3E5CE319F3  RELEASED
after : 2A66047193024D9C4D42C7B0D1577A7B1E6CCB03  RELEASED
```

read back from `world.creature`: all 17 non-Sanctum guids `PhaseId 0` (11800200…11800216), 11800217
`27428`; `wow_sql_migration check --tree stacks/active/hub-probe/tree` → `verdict: ok` before the apply.

*Cleanliness note for the integrator:* this file's head comment still reads "Phasing mirrors the shipped
zone-15969 siblings … 27731" (stale — the rows below it are `0`), and a duplicate of the new phasing note
sits at the tail. Both are comment-only; the patch tool cannot delete a line that itself begins with
`--` (the `---` deletion marker collides with the diff header), so the fix is a manual two-line edit. The
SQL is unaffected.

### 9.9 Jovia's vendor list: owner-supplied second source (2026-10-03)

The owner pasted wowhead's Sells table for `npc=239630` verbatim: items **260254-260264** — Kale'thas
Sunsalad, Managi Roll, Luxurious Omelette, Ghostlands Pepper, Purified Cordial, Everspring Water,
Springrunner Sparkling, Bloom Nectar, Fairbreeze Feast, Silvermoon Soiree Spread, Quel'Danas Rations;
stack 5, level 80-90, "Food or Drink", 3g50s-4g50s. That is **exactly** the 11 rows this migration
authored from the build-66263 sniff (§3.4 / §5), ids and order both: 260254, 260255, 260258, 260259,
260256, 260257, 260260, 260261, 260262, 260263, 260264 — so the retail list and the sniff now corroborate
each other on an independent, owner-supplied source. (The wowhead page is JS-rendered and cannot be read
from this host; the paste is the owner's own reading of it.)

## 10. HubFinish slice (2026-10-03): vendor stocks, Sanctum duplicate fix, floor re-walk

### 10.1 Vendor stocks authored (migration section 4)
* **247804 Innkeeper Delaniel** - `npcflag` 65665 (GOSSIP|VENDOR|INNKEEPER, same as Jovia) + 11
  `npc_vendor` rows copied from 239630 (same slots/items/prices). Source: wowhead live (owner) - the
  same 11 items as Jovia; the build-66263 sniff and the owner's Sells paste agree id-for-id.
* **264056 Disguised Decor Duel Vendor** - `npcflag` **129** (GOSSIP|VENDOR; the parent corrected the
  originally-given 65664, which is 0x10080 = VENDOR|INNKEEPER per `UnitDefines.h:336`) + 12
  `npc_vendor` rows, slots 1..12 in list order: 268457, 269613, 269614, 269636, 269641, 271162,
  272441, 272442, 272443, 272444, 272445, 272446. Source: wowhead live (owner). **Caveat recorded
  in the migration:** these items have BuyPrice 0 in the client DB2 and `npc_vendor` has no price
  column, so they sell at the item's own BuyPrice = 0 (free); the retail cost is a currency/gold this
  schema cannot express. No `ExtendedCost` is invented.
* Read back after the real updater re-applied the file: `npc_vendor` 239630 = 11, 247804 = 11,
  264056 = 12; `creature_template.npcflag` 247804 = 65665, 264056 = 129.

### 10.2 Sanctum duplicate dropped
The authored `11800217` (235787, Sanctum of Light 16333, PhaseId 27428) duplicated the shipped TDB
row **11000754** (same entry/area/phase). The INSERT row is dropped and the header says why; the
`DELETE` range still covers `11800217` so the row an earlier revision of this file inserted is
removed too. Read back: `creature WHERE id=235787 AND zoneId=15969` = **1** (only 11000754);
`creature WHERE guid=11800217` = 0; the 17 spawned rows 11800200-11800216 are present.

### 10.3 Floor re-walk (client) - 4 columns re-measured, FloorZ == authored z
Two input-path defects found while re-running the walk:
* `client.sh type` (keyinject's `type` action) does **not** deliver characters in this image; the
  edit box stayed empty. `client.sh key` (raw evdev keycodes) **does** land - `key m` opened the
  World Map and `key h e l l o` put `Say: hello` in the chat edit box.
* Escape **toggles** the ESC Game Menu, so the roster's `Escape Escape Escape` (an odd count) leaves
  the menu OPEN; every later typed command is then swallowed. That - not a lost input capability -
  is what stalled the 17-column walk in section 9.5 (crop: `probe-b/input-menu-open-blocker.jpg`,
  the menu "Exit Game / Return to Game" visible over the chat).

Measured this slice at the z=100 probe (`.gps` reply; crops `probe-b/walk-<entry>-gps.jpg`):

| entry | authored z | client landed Z | FloorZ | area | verdict |
|---|---|---|---|---|---|
| 239621 Auctioneer Vynna | 73.08827 | 73.088287 | **73.088966** | 16079 The Bazaar | match (0.0007) |
| 239625 Auctioneer Jenath | 72.057625 | 72.057625 | **72.058450** | 16079 The Bazaar | match (0.0008) |
| 239628 Auctioneer Feynna | 72.05968 | 72.059677 | **72.058350** | 16079 The Bazaar | match (0.001) |
| 243111 Auctioneer Caidori | 64.77604 | 78.297501 (mid-fall) | **64.775896** | 16084 The Royal Exchange | match (0.0001) |

All four confirm the authored `position_z` is the walkable **FloorZ**, not a roof. The other 12
columns could not be re-measured before the cap (the open menu swallowed their replies; the 16
teleports did execute - every shot has a distinct md5); their authored z comes from the same z=100
method in `332-hub-floor-probe` section 5 and **no correction is made without a measurement** (a
guessed z is never written).

### 10.4 DBErrors delta: 0
The edited file was re-applied through the **real updater** twice (`op=build sqlOnly=true`; sql/ is
the container's read-only mount): `updates` -> `2026_10_02_05_world_silvermoon_hub_spawns.sql
RELEASED` after each. `logs/worldserver/DBErrors.log`: 3568 lines, `grep -c` for the 12 decor ids,
247804, 264056, `118002*`, `silvermoon_hub`, 235787 = **0**. The 12 decor ids are absent from the
hotfix `item`/`item_sparse` override tables (563 rows there - not the 12.x catalog); the client DB2
is the source, and the load-time DBErrors delta is the existence check.

### 10.5 Report-only gaps (no invention)
* **239639 Skymaster Skyles (taxi):** the taxi menu is DB2-driven (`sTaxiNodesStore`/`TaxiPathGraph`
  + the player's taximask, `GossipOptionNpc::Taxinode` -> `SendTaxiMenu`); there is **no per-NPC or
  SQL taxi network to author**. GOSSIP|FLIGHTMASTER is set. If the menu is empty in-client the
  measurable cause is `curloc == 0` (no `TaxiNodes.db2` node near the hub) - reported, not authored.
* **239673 Magistrix Narinth / 261304 Archmage Celindra:** a trainer/vendor list **is sourceable**
  (wowhead listview, same method as the vendors) - *sourceable, not fetched; main session will
  fetch it*. Not a "no source" gap. Their gossip menu text is authored; no trainer rows invented.
* **240936 Guard Captain Goldblade:** quest **88720 does not exist** in this world DB (the query
  returns nothing); the only neighbouring quest is 88719 "A Voice from the Light"
  (`AllowableRaces` = all). No guard script (`npc_guard` ScriptName) authored.
* **249174 Sin'dorei Fruit Vendor:** no stock exists in any source; left inert (`npcflag` 0) - the
  service is answered as absent, not fabricated.

## 11. The input question settled (2026-10-02, slice `hubwalk`, branch `slice/hubwalk`)

### 11.1 Setup, and a trap found first

`client.sh <slice> launch` **does not replace a client that is already running**: after `op=new …
launch=true` had started one, a later `launch --no-harness` left **two** `Wow.exe` in the container
(`pgrep -a Wow.exe` -> PIDs 222 and 698). The compositor then showed the *new* client's login form
while the old one was still in world, so three "arm" shots of a first attempt went into the login
form's e-mail/password fields (and `Escape` opened the *launcher's* Game Menu) - a null result, not an
input defect. Recovery that worked: `./client.sh hubwalk restart` (the container restart kills both),
`launch --no-harness`, then `enter-world`. Two facts for the next run: `enter-world` needed **two**
Returns (the first is consumed by the login form / character screen: *"Return did not enter the world
yet - sending it again"*), and `in world: Amelia is online` is a **DB** check that precedes the render -
a shot right after it shows the loading screen, so wait ~10 s before reading a frame.

Fresh client, **no `Escape` before arm 1**, all five arms run back-to-back (one ~18 s sequence), a `shot`
1 s after each; the chat frame accumulates, so one frame per arm carries the whole series. The client
shows its own local time in the chat stamp (`02:43` while the host clock read 19:43).

### 11.2 The five arms, verbatim

| arm | command | chat frame (verbatim lines added by that arm) | committed crop |
|---|---|---|---|
| -- | fresh, in world, nothing open | (only the server welcome text) | `probe-b/arm1-type-menu-closed.jpg` (contains arm 1) |
| 1 | `type "test one"`, nothing open | `02:43 [Amelia] says: test one` | `probe-b/arm1-type-menu-closed.jpg` |
| 2a | `key Escape` | the **Game Menu** is up (Options / What's New / Edit Mode / Support / Macros / Log Out / Exit Game / Return to Game) | `probe-b/arm2-esc-menu-open.jpg` |
| 2b | `type "test two"`, menu still open | `02:43 [Amelia] says: test one` + `02:43 [Amelia] says: test two` | `probe-b/arm2-type-lands-with-menu-open.jpg` |
| 3a | `key Escape` again | menu **closed**, the world is visible again | `probe-b/arm3-esc-menu-closed.jpg` |
| 3b | `type "test three"` | + `02:43 [Amelia] says: test three` | `probe-b/arm3-chat-test-three.jpg` |
| 4 | `exec 'keyinject -d 50 -D 60 key k:28 sleep 600 type "test four" sleep 250 key k:28'` | + `02:43 [Amelia] says: test four` | `probe-b/arm4-chat-raw-pacing-test-four.jpg` |
| 5 | `type "test one"` again (repeat of arm 1) | + `02:43 [Amelia] says: test one` | `probe-b/arm5-chat-repeat-test-one.jpg` |

The arm-5 frame reads, top to bottom:

```
02:43 [Amelia] says: test one
02:43 [Amelia] says: test two
02:43 [Amelia] says: test three
02:43 [Amelia] says: test four
02:43 [Amelia] says: test one
```

### 11.3 Verdict

* **`type` is reliable on a clean UI state** - arms 1, 3b, 5 landed first try, and arm 4 (the same
  string through raw `keyinject` at `-d 50 -D 60`) landed too, so the failure is not pacing and not the
  `type` wrapper.
* **The ESC Game Menu is *not* the blocker** - measured, not inferred: arm 2b's frame shows the menu
  still up *and* `test two` in the chat at the same time (`probe-b/arm2-type-lands-with-menu-open.jpg`).
  `Escape` is a plain toggle (arm 2a open, arm 3a closed from the same key), so an odd count leaves it
  open, but typing still lands while it is open.
* **The string path is not broken.** Section 10.3's "the open menu swallows typed commands" reading was
  an *ordering/UI-focus* artifact: the failing state in section 9.3 is one where a **UI panel holds
  keyboard focus** (the Spellbook, opened by the stray letter of a garbled string); in that state the
  next `type`'s opening `Return` no longer opens the chat box. That state was **not** reproduced here
  (our arms 1-5 never opened a panel), so the correct statement is: *a focused UI panel blocks `type`;
  the ESC Game Menu alone does not*, and the 17-column walk below was run with a shot-verified clear
  state before each command.
* Side finding: there is **no `WoWChatLog.txt`** (chat logging off - `logs/` holds 0-byte
  `General.log`/`Connection.log`), so the file oracle needs `/chatlog` typed first; not needed, the
  screenshots carry the text.

## 12. All 12 remaining floor columns re-measured (client `hubwalk`, 2026-10-02)

### 12.1 Method, and the two traps that ate the first two attempts

`.go xyz <x> <y> 100 0` (the trailing `0` is the **map id**) -> `.gps` -> read **FloorZ** (the surface
under the character) and the `Map: ... Area: ...` line. Two traps, both measured here:

1. The first `.go` out of the Stockade (map 34) is a **map load**: the loading screen eats the next
   `type`'s opening `Return`, after which the string is delivered to the UI as hotkeys - the first
   pass's column-1 shot is the loading screen and column-2's is the **Spellbook** open over an empty
   `Say:` box. Every later column in that pass was silent.
2. A z=100 drop is **lethal** (fall damage): at 239673 (floor 45.55, a 54-yd drop, level 17) Amelia
   **died**, and the **Release Spirit dialog** then swallowed every later command - a second,
   independent instance of section 11's "a focused dialog blocks the input path"
   (`probe-b/hubwalk-fall-death-release-spirit-dialog.jpg`).

Recovery that worked: console `.revive Amelia` (`cs_misc.cpp:627` `HandleReviveCommand`, `Console::Yes`),
then in-game `.cheat god` (`cs_cheat.cpp:45`, `Console::No`) - confirmed by the 251062 probe, whose
56-yd drop survived with the health bar full. All 12 columns below were measured in that state.

### 12.2 Verdicts (client `.gps`, verbatim from the committed crops)

| entry | name | authored z | client landed Z | FloorZ | subzone (client `Area:`) | verdict |
|---|---|---|---|---|---|---|
| 243113 | Auctioneer Ithillan | 64.77434 | 64.775200 | **64.773270** | 16084 The Royal Exchange | match (0.001) |
| 243114 | Auctioneer Tandron | 64.74633 | - | **64.746124** | 16084 The Royal Exchange | match (0.0002) |
| 239639 | Skymaster Skyles | 49.00751 | 49.006950 | **49.006992** | 16079 The Bazaar | match (0.0005) |
| 239664 | Ceera | 90.22427 | 90.224068 | **90.221825** | 16079 The Bazaar | match (0.002) |
| 239673 | Magistrix Narinth | 45.546204 | 45.547306 | **45.545437** | 16079 The Bazaar | match (0.0008) |
| 240936 | Guard Captain Goldblade | 66.850464 | 66.849289 | **66.848541** | 15969 Silvermoon City | match (0.002) |
| 261304 | Archmage Celindra | 71.762436 | 71.762436 | 71.289322 | 16082 Murder Row | match (resting Z == authored to 6 dp) |
| 248629 | General Amias Bellamy | 18.751549 | 18.751705 | **18.750450** | 16079 The Bazaar | match (0.001) |
| 249174 | Sin'dorei Fruit Vendor | 18.752056 | 18.751549 | **18.750450** | 16079 The Bazaar | match (0.0005) |
| 251062 | Rugged Stablehand | 44.1 | 44.041819 | **44.058281** | 16088 Falconwing Square | match (0.042; `GroundZ 44.101929` reproduces the console 44.1) |
| 264056 | Disguised Decor Duel Vendor | 61.41779 | 51.929806 | **51.929867** | 16088 Falconwing Square | **CORRECTED -> 51.929867** |
| 235787 | Lor'themar (shipped row 11000754) | 48.25809 | 48.257797 | **48.256554** | 16333 Sanctum of Light | match (0.0003) - report only, not authored here |

Verbatim client lines (the committed `hubwalk-<entry>-gps.jpg` crops carry the whole block):

```
243113  X: 8418.429688 Y: -5226.830078 Z: 64.775200   Map: 0 (Eastern Kingdoms) Zone: 15969 (Silvermoon City) Area: 16084 (The Royal Exchange)
        GroundZ: 113.631599 FloorZ: 64.773270 MinHeight: -1000.000000 Have height
239639  X: 8440.879883 Y: -4766.600098 Z: 49.006950   GroundZ: 18.792984 FloorZ: 49.006992
239664  X: 8553.129883 Y: -4760.990234 Z: 90.224068   GroundZ: 72.034805 FloorZ: 90.221825
239673  X: 8553.129883 Y: -4811.500000 Z: 45.547306   GroundZ: 124.422638 FloorZ: 45.545437
240936  X: 8459.589844 Y: -5019.169922 Z: 66.849289   Area: 15969 (Silvermoon City) GroundZ: 66.848541 FloorZ: 66.848541
261304  X: 8566.747070 Y: -4817.030273 Z: 71.762436   Area: 16082 (Murder Row)       GroundZ: 71.289322 FloorZ: 71.289322
248629  X: 8594.290039 Y: -4615.069824 Z: 18.751705   GroundZ: 18.750450 FloorZ: 18.750450
249174  X: 8657.900391 Y: -4654.350098 Z: 18.751549   GroundZ: 18.750450 FloorZ: 18.750450
251062  X: 8268.767578 Y: -4182.907227 Z: 44.041819   Area: 16088 (Falconwing Square) GroundZ: 44.101929 FloorZ: 44.058281
264056  X: 8339.860352 Y: -4216.580078 Z: 51.929806   Area: 16088 (Falconwing Square) GroundZ: 35.607525 FloorZ: 51.929867
235787  X: 8452.110352 Y: -4609.450195 Z: 48.257797   Area: 16333 (Sanctum of Light)  GroundZ: 18.815533 FloorZ: 48.256554
243114  (crop starts at the reply's second line) FloorZ: 64.746124  Area: 16084 (The Royal Exchange)
```

**The one correction:** 264056's authored `61.41779` is not a surface at the authored pin - from z=100
the character rests at **51.929806**, `FloorZ 51.929867`, `GroundZ 35.607525`, and `.npc info` shows the
pre-correction creature hovering at 61.417801 (§13). The migration now carries `51.929867` for row
11800216. Every other column's authored z is the walkable surface (within 0.002 yd; 251062 0.042, and
its `GroundZ 44.101929` reproduces the `ResolveGroundHeight` 44.1 the row documented).

Subzone notes: the `Area:` line was read verbatim for 243113, 243114, 240936, 261304, 251062, 264056 and
235787. For 239639/239664/239673/248629/249174 the crop window starts at the reply's `X:` line, so the
subzone is the authored `areaId 16079 (The Bazaar)` - the same tiles section 10.3 read as
`Area: 16079 (The Bazaar)` in-client - and the frames show the Bazaar's own nametags
(`Magistrix Narinth <Portal Trainer>`, `probe-b/hubwalk-239673-narinth-nameplate.jpg`).

### 12.3 Apply proof

`wow_sql_migration check --tree stacks/active/hubwalk/tree` -> `verdict: ok` (all four DBs `pending=0`).
Re-applied by the **real updater** (`op=build sqlOnly=true`; `sql/` is the container's read-only mount),
read back from `world.updates`:

```
2026_10_02_05_world_silvermoon_hub_spawns.sql  RELEASED  7293B35DBFF6E67310EEE377A05A3D473CC8C586
```

(before the edit: `C2CE9D6CAFA25D9165D8B6B2BD7509BCA2469121`), and `world.creature.position_z` for guid
11800216 = **51.9299** (11800215 unchanged, 44.1). `DBErrors.log`: 3568 lines, `grep -c` for the 18
entries / `118002*` / `silvermoon_hub` = **0** (delta 0).

## 13. Three client proofs (the NPC is there and answers)

Method: `.go xyz <pin> 0` -> `/target <name>` -> `.npc info` -> shot; the `*-npcinfo.jpg` crop is the chat
reply, the `*-world.jpg` crop the same frame (target frame + the NPC in the world).

* **247804 Innkeeper Delaniel** - `probe-b/proof-247804-delaniel-npcinfo.jpg`, `...-world.jpg`:

```
Position: 8609.259766 -5215.600098 78.154800
NPC Flags: 65665
* has gossip menu (0x1)
* is vendor (generic) (0x80)
```

  (the authored row is exactly 8609.26 / -5215.60 / 78.15481 with `npcflag 65665`.)

* **248629 General Amias Bellamy** - `probe-b/proof-248629-bellamy-npcinfo.jpg`, `...-world.jpg`:

```
Armor: 484
Position: 8594.290039 -4615.069824 18.751499
React state: AGGRESSIVE
Active AI: AggressorAI
Flags Extra: 0
NPC Flags: 1
```

  (`NPC Flags: 1` = GOSSIP, as authored.)

* **264056 Disguised Decor Duel Vendor** - `probe-b/proof-264056-decorvendor-npcinfo.jpg`, `...-world.jpg`:

```
Armor: 387
Position: 8339.860352 -4216.580078 61.417801
NPC Flags: 129
* has gossip menu (0x1)
```

  (`129` = GOSSIP|VENDOR as authored. The `Position` z is the **pre-correction** row - the shot predates
  the §12.3 apply; after it the row is 51.9299.)

Bonus from the walk's own frames: 239673's `.gps` shot shows the NPC with its nametag
(`Magistrix Narinth <Portal Trainer>`), and 247804's target frame names the innkeeper.
