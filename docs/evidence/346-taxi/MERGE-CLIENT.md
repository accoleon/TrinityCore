# Item 346 phase 4 — the warband taxi mask on the **client** (slice `slice346-taximerge`)

Companion to `EVIDENCE.md` (the phase-4 server-side proof, branch `slice/slice346-taxi` →
`bots` `b087c688a133`). Phase 4 is already integrated; this file closes the one gap §4b of
`docs/history/item346-warband-port-2026-10-06.md` names: the merge was only ever proven with stored
data, never on the flight map. **No source change** — evidence only.

* Branch `slice/slice346-taximerge` (worktree `stacks/active/slice346-taximerge/tree`), based on
  `bots` `787b33f68171`; worldserver banner `TrinityCore rev. 787b33f68171 … (slice/slice346-taximerge
  branch)`, 2 bots online.
* Client traps cleared first (verbatim, as §5 hazard 2 prescribes): Wine build
  `CurrentBuild`/`CurrentBuildNumber` = `26100` + `ProductName="Windows 10 Pro"` + `DisplayVersion="24H2"`
  on **both** `HKLM\Software\Microsoft\Windows NT\CurrentVersion` and the `Wow6432Node` twin, via the
  prefix's own `proton-cachyos-slr/files/bin/wine reg add` run as uid 1000 (the launcher uses
  `setpriv --reuid=${CLIENT_UID}`); `wineserver -k`; `/etc/machine-id` created (it is tmpfs and had
  vanished since the container start). The launcher then came up first try.
* Client driven with `client.sh` (`harness=off` / `--no-harness`): `launch`, character-select clicks,
  `enter-world` (Return), `key`/`type` (a `/run SetBinding("F","INTERACTTARGET")` + `/target` + `f`),
  `move`+`click` on the flight map, `shot` (client-area exact, 1280x720 at 0,0).

## Boot health

```
op=logs grep="Missing name|DBErrors|ERROR" match=count
0   Missing name
0   DBErrors
0   ERROR
```

No probe was added (nothing to revert; `grep` for any added marker is moot — the tree is untouched).

## The mechanism (why the A/B is the merge and nothing else)

`WorldSession::SendLearnNewTaxiNode` (`Handlers/TaxiHandler.cpp:129`) learns **only the nearest taxi
node to the flight master it is called on** — i.e. that flight master's *own* node — and immediately
`CHAR_REP_WARBAND_TAXI_MASK`s the account row (`:150-158`). Flying a taxi route learns nothing
(`Player::ActivateTaxiPathTo` never touches the mask; a destination you can fly to is by definition
already known). So a *new* account node requires standing at a flight master the character lacks.
`Player::LoadFromDB` then ORs the account row into the character's own mask through
`PlayerTaxi::MergeAccountTaxiMask` at login (`Player.cpp:18900-18904`), and `SaveToDB` writes the
converged mask back.

Mask format: a `TaxiMask` is `uint32[field]`; node `N` is bit `(N-1)%32` of field `(N-1)/32`
(`PlayerTaxi.h:59-63`). So node **4** = bit 3 of field 0 = `0x8`. Field 0 `34 = 0b100010` (nodes 2, 6)
→ `42 = 0b101010` (nodes 2, 4, 6): exactly node 4.

## Fixture (all in the slice's own DB)

Battlenet account **1** = game account `1#1`: Chana (1), Amelia (2), Kath (3), Andra (4), Rayna (8).
`warband_taxi_mask` had **no bnet-1 row** at the start (only the template's bnet-2 row `178 136 …`).

* **X = Andra (guid 4, level 90)** — moved *offline, by SQL* (hazard 10) to Thor, the Sentinel Hill
  flight master (map 0, zone 40 Westfall, `-10551.9, 1034.39, 56.95`; node 4 = "Sentinel Hill,
  Westfall", DB2 `CharacterBitNumber 4`).
* **Y = Rayna (guid 8, level 10)** — moved the same way to **Dungar Longdrink** (map 0, zone 1519,
  `-8835.3, 490.4, 109.7`; node 2 = "Stormwind, Elwynn").

Before anything moved:

```
SELECT guid,name,account,level,map,zone,online,taximask FROM characters WHERE guid IN (4,8);
4  Andra 1 90 0 1519 0  34 0 0 6 0 0 1 0 0 0 0 32 8 … 128 1 … 32 16 0 0 0 140 …
8  Rayna 1 10 0 1519 0  34 0 0 6 0 0 1 0 0 0 0 32 8 … 128 1 … 32 16 0 0 0 140 …
SELECT battlenetAccountId,taximask FROM characters.warband_taxi_mask;
2  178 136 0 6 …            -- the only row; bnet 1 absent
```

No teleport and no cross-map handshake is used anywhere — the offline SQL move is why the headless
client's known cross-map `.tele` failure (§4b) does not apply.

## Acceptance 1 — BEFORE: Y's flight map without the account mask

Rayna (Y) logged in at Dungar, targeted him, `f` → the **flight map opened directly**
(`merge-before-06-taximap.png`). Rayna's own mask field 0 is `34` (nodes 2, 6) and the bnet-1 account
row did not exist, so node 4 is not in either. `merge-before-region.png` is the southern-EK crop: the
green current-node marker (Stormwind) with **no gryphon in Westfall / south of it**.

## Acceptance 2 — LEARN: X's flight master writes the account row and X's own mask

Andra (X) logged in at Thor (`merge-learn-15-thor-interact.png`); the interact gossip was the
learn trigger (Server wrote the account row at that instant, before any save):

```
SELECT guid,name,LEFT(taximask,8) FROM characters WHERE guid IN (4,8);
4  Andra  34 0 0 6        -- not yet saved
8  Rayna  34 0 0 6
SELECT battlenetAccountId,LEFT(taximask,8) FROM characters.warband_taxi_mask;
1  42 0 0 6               <-- bnet-1 row created, node 4 set
2  178 136
```

Andra then drove a **real taxi route** (the taxi-map click + accept): the flight gossip option
"…I've got an important message to deliver!" (`merge-learn-17-flight-option.png`), the map
(`merge-learn-18-andra-map.png`), clicked **Stormwind** (hover `merge-learn-20-hover2` →
"Stormwind, Elwynn") and lifted off (`merge-fly-21-on-taxi.png`); the character select afterwards
shows her at **Elwynn Forest** (`merge-fly-24-andra-elwynn.png`). `console saveall` then persisted
her own mask:

```
guid 4  Andra  42 0 0 6 …    -- 34 → 42 (node 4 added), byte-identical to the account row
bnet 1         42 0 0 6 …
bnet 2        178 136 0 6 …  -- untouched
```

Both strings are byte-identical `42 0 0 6 0 0 1 0 0 0 0 32 8 0 … 128 1 0 … 32 16 0 0 0 140 0 …` — the
`CHAR_REP` arm in `SendLearnNewTaxiNode` fired (verbatim full strings in the SQL transcript above).

## Acceptance 3 — AFTER: Y gains the node *through the login merge*

Rayna relogged at Dungar (she never went near Thor). At login `MergeAccountTaxiMask` ORed node 4 into
her in-memory mask. Opening the flight map now shows an **additional gryphon in Westfall**; hovering
it (`merge-after-29-hover-sentinel.png`) gives the verbatim tooltip:

```
Sentinel Hill, Westfall
5
```

`merge-after-region.png` is the same southern-EK crop as the before shot: identical framing/zoom, one
extra gryphon. `merge-ab-sidebyside.jpg` puts them side by side (left = before, right = after).
`merge-ab-diff.png` / `merge-ab-diff.txt` are an ImageMagick `compare -metric AE` of the two full
screenshots: **`6127.11 (0.00664834)`** — only **0.66 %** of pixels differ, i.e. the two maps are at
the same pan/zoom and the change is local to the newly-drawn node.

Rayna's **stored** mask converged on her next save (`console saveall`):

```
guid 8  Rayna  34 0 0 6 …  →  42 0 0 6 …
```

All three rows are now byte-identical `42 0 0 6 …` — character X, character Y, and the account row.

## Acceptance 4 — control (different battlenet account)

Storage is keyed per battlenet account and the `REPLACE` targets one id; the bnet-2 row was never
touched and lacks node 4 (field 0 `178 = 0b10110010`, bit 3 = 0):

```
SELECT battlenetAccountId,LEFT(taximask,12) FROM characters.warband_taxi_mask ORDER BY 1;
1  42 0 0 6 0 0
2  178 136 0 6
SELECT (CAST(SUBSTRING_INDEX(taximask,' ',1) AS UNSIGNED) & 8) AS node4 FROM … WHERE battlenetAccountId=2;
0
```

Same-account control: **Amelia** (guid 2, bnet 1) has still not logged in since the learn and her own
row stays `34` (only the account row and the two logged-in characters moved). Different-account
character **Halian** (guid 16, account 12 → bnet 2) stays `34 0 0 6`.

**Not driven:** a *bnet-2 client login* (the slice's client logs in on bnet 1 only; switching needs a
second client login). The cross-account negative therefore rests on the row-key isolation and the
untouched bnet-2 rows, not on a driven bnet-2 relog — exactly the residual the phase-4 file already
recorded.

## What each screenshot proves

| file | proves |
|---|---|
| `merge-before-04-rayna-dungar.png` | Rayna logged in at Dungar Longdrink (Gryphon Roost), before any merge |
| `merge-before-06-taximap.png` | Y's flight map **without** node 4 (the before state) |
| `merge-before-region.png` | same crop: no gryphon in Westfall |
| `merge-learn-15-thor-interact.png` | X (Andra) at Thor — the learn interaction |
| `merge-learn-17-flight-option.png` | the flight-master gossip option opens the map |
| `merge-learn-18-andra-map.png` | X's map (many nodes) after learning node 4 |
| `merge-fly-21-on-taxi.png` | X genuinely flying the Sentinel Hill → Stormwind taxi |
| `merge-fly-24-andra-elwynn.png` | X arrived (character select shows "Elwynn Forest") |
| `merge-after-26-rayna-dungar.png` | Y back at Dungar for the after pass |
| `merge-after-28-taximap.png` | Y's map **with** the extra Westfall gryphon |
| `merge-after-29-hover-sentinel.png` | that gryphon's tooltip: "Sentinel Hill, Westfall" |
| `merge-after-region.png`, `merge-ab-sidebyside.jpg`, `merge-ab-diff.{png,txt}` | the A/B: same framing, one node added |

## Not proven / deviations

* **Deviation from the task's literal fixture**: X was SQL-moved to Thor rather than kept at Dungar,
  because TrinityCore learns only the *interacting* flight master's own node (above), and Dungar's
  node (2) is one any level-1 Stormwind character already has — a Dungar interaction changes nothing
  for X. X then flew a **real taxi route** (Thor → Stormwind) so the taxi-click path was driven too.
* **Not proven**: a bnet-2 client login (see Acceptance 4). Everything else above is from the running
  client and the DB read back after `saveall`.
