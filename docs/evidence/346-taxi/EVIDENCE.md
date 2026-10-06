# Item 346 phase 4 — warband taxi mask (slice `slice346-taxi`)

Branch `slice/slice346-taxi`, worktree `stacks/active/slice346-taxi/tree`.
Fork reference: `third-party-cores/stefalwow` @ `33d5265bc037` (phase-4 slice of the taxi commit
`40b6023e5f`).

## What was ported

* `sql/updates/characters/master/2026_10_06_01_characters_warband_taxi_mask.sql` — the fork's
  `sql/custom/characters/Warband/Warband_taxi_characters.sql` verbatim; id from
  `tools/sql-migration/wow-sql-migration next --db characters --stream tree`.
* `CharacterDatabase.{h,cpp}` — `CHAR_SEL_WARBAND_TAXI_MASK` / `CHAR_REP_WARBAND_TAXI_MASK` (fork names
  and SQL text).
* `PlayerTaxi.{h,cpp}` — `LoadTaxiMaskFromString()` + `MergeAccountTaxiMask()`.
* `Player.h` / `Player.cpp` — `PLAYER_LOGIN_QUERY_LOAD_WARBAND_TAXI_MASK`, the merge in `LoadFromDB`,
  `_SaveAccountTaxiMask()` called from `SaveToDB`.
* `TaxiHandler.cpp` — the two persistence arms (`SendLearnNewTaxiNode`, `SendDiscoverNewTaxiNode`) with
  the `TaxiNodeFlags::NotAccountWide` skip (fork `:152-158,174-181`).
* `CharacterHandler.cpp` — `LoginQueryHolder` carries the battlenet account id and queues the mask query.
* **No config key** added; nothing from phase 5 touched; the committed tree is **probe-free**.

## Migration applies through the real updater

Worldserver boot log:

```
>> Applying update "2026_10_06_01_characters_warband_taxi_mask.sql" '12B5AED'...
```

```
SELECT name FROM updates WHERE name LIKE '%warband_taxi%';
2026_10_06_01_characters_warband_taxi_mask.sql
```

```
SHOW CREATE TABLE warband_taxi_mask;
CREATE TABLE `warband_taxi_mask` (
  `battlenetAccountId` int unsigned NOT NULL,
  `taximask` text COLLATE utf8mb4_unicode_ci NOT NULL,
  PRIMARY KEY (`battlenetAccountId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
```

`wow-sql-migration check --tree stacks/active/slice346-taxi/tree` → `verdict: ok`. Build green
(worldserver + 2 bots online); boot-log grep for `Missing name|DBErrors` → no matches.

## Fixture

One battlenet account **1** = game account `1#1`, characters **Andra** (guid 4, lvl 90, map 0,
Stormwind), **Chana** (guid 1, lvl 9, map 609), **Amelia** (guid 2), **Rayna** (guid 8). A second
battlenet account **2** carries the bot pool (Trailbot account 4, Furybot account 5, …).

Client drove: `launch` → `enter-world` as Andra (map 0 via the character-select click — a *same-map*
teleport), then relog to Chana. **Cross-map (far) teleports do not complete on this headless client**
(only near/same-map ones do) — that is why Chana (map 609) could not be walked to a flight master.

## Proof 1 — learn-triggered persistence (client interaction, verbatim SQL)

Andra stood **at Thor, the Sentinel Hill / Westfall flight master** (creature entry 523, spawn guid
275147, map 0 `-10553.6, 1034.42, 56.96`), reached with
`console ".tele name npc id Andra 523"` (same map → lands). Interacting with him
(`/target Thor`, `key f` after `/run SetBinding("F","INTERACTTARGET")`) opened his gossip window
(`20261006-085851-anda-interact.png`), i.e. the flight-master gossip path
`Player::PrepareGossipMenu` → `WorldSession::SendLearnNewTaxiNode`, which learned
**node 4 = "Sentinel Hill, Westfall"** (`wow_db2 get TaxiNodes --id 4`: Name `Sentinel Hill, Westfall`,
ContinentID 0, CharacterBitNumber 4) and persisted it.

Before:

```
SELECT guid, taximask FROM characters WHERE guid=4;      -- Andra
4   34 0 0 6 0 0 1 0 0 0 0 32 8 0 … 16 0 … 128 1 … 32 16 … 140 …
SELECT battlenetAccountId, taximask FROM warband_taxi_mask WHERE battlenetAccountId=1;
1   34 0 0 6 0 0 1 0 0 0 0 32 8 0 … 16 0 …        -- field 0 = 34 (nodes 2, 6)
```

After (`console saveall`; both rows byte-identical):

```
SELECT guid, taximask FROM characters WHERE guid=4;      -- Andra
4   42 0 0 6 0 0 1 0 0 0 0 32 8 0 … 16 0 … 128 1 … 32 16 … 140 …
SELECT battlenetAccountId, taximask FROM warband_taxi_mask WHERE battlenetAccountId=1;
1   42 0 0 6 0 0 1 0 0 0 0 32 8 0 … 16 0 … 128 1 … 32 16 … 140 …
```

`34` → `42` in field 0 is exactly node **4** (`34 = 0b100010` nodes 2,6 → `42 = 0b101010` nodes 2,4,6).
Andra's per-character row and the `warband_taxi_mask` row for `battlenetAccountId` **1** both carry the
newly learned bit, and the account row is byte-identical to her character row — the `CHAR_REP` arm runs.

## Proof 2 — merge (server-side; the client surface could not show it)

The learned node 4 now lives in `warband_taxi_mask` for battlenet account 1. **Chana** (guid 1, same
battlenet account) had **no** node 4:

```
SELECT guid, taximask FROM characters WHERE guid=1;      -- Chana before her relog
1   34 0 0 6 …        -- field 0 = 34 (nodes 2, 6), no node 4
```

She was then entered world from the character select (no flight-master interaction at all — she is on
map 609, which has no flight master), and after `console saveall`:

```
SELECT guid, name, SUBSTRING_INDEX(taximask,' ',1) AS field0 FROM characters WHERE guid IN (1,2,4);
1   Chana    42      -- gained node 4 purely by logging in
2   Amelia   34
4   Andra    42
```

Chana's field 0 went `34 → 42` **without her having learned anything**; the only code path that adds a
stored account node to a fresh character mask is `PlayerTaxi::MergeAccountTaxiMask` from
`PLAYER_LOGIN_QUERY_LOAD_WARBAND_TAXI_MASK` at `Player::LoadFromDB`. So the merge reached the second
same-account character via the real login query.

**Which proof was used:** server-side (the stored per-character mask converges on login). The preferred
client proof — a screenshot of Chana's flight map offering Sentinel Hill — was **not** obtainable: Chana
is on map 609, whose cross-map teleports never complete in this headless client, so no flight master was
reachable for her; the account holds no other map-0 character that had not already learned node 4. No
ERROR probe was added (the committed tree is probe-free).

## Proof 3 — negative control

Two independent facts:

1. **Same-account, before A's save:** Amelia (guid 2, battlenet account 1) still has `34` — no node 4 —
   because she has not logged in since A learned it (the acceptance's explicit
   "same-account character before A's save" control).
2. **Storage is keyed per battlenet account** and the write never crossed:

```
SELECT battlenetAccountId, taximask FROM warband_taxi_mask;
1   42 0 0 6 0 0 1 0 …        -- nodes 2,4,6 + bnet-1-only 837 etc.
2   58 8 0 6 0 0 1 0 …        -- nodes 2,4,5,6 + 36,258,290,771,1511 … ; different row, own nodes
```

The learn used `REPLACE INTO warband_taxi_mask (battlenetAccountId, taximask) VALUES (1, …)` — only the
bnet-1 row — and `CHAR_SEL_WARBAND_TAXI_MASK` selects `WHERE battlenetAccountId = ?`, so a bnet-2
session can only ever merge the bnet-2 row.

Not driven: a *cross-account client login* (the slice's client account is battlenet 1; a bnet-2
character login was not staged), so the cross-account negative rests on the row-key isolation above
plus the bnet-2 row being untouched, not on a driven bnet-2 relog.

## Screenshots (1280x720, client-area exact; `screens/`)

* `20261006-085809-andra-thor.png` — Andra at Thor, Sentinel Hill (sent by `console .tele name npc id`).
* `20261006-085851-anda-interact.png` — Thor's flight-master gossip window (the learn trigger).
* `20261006-085951-chana-sel.png` — the warband character select used to relog to Chana (B).
* `20261006-085132-at-krill.png`, `20261006-085329-at-thor.png`, `20261006-085402-home.png` — earlier
  attempts (Chana on map 609; the far teleports that never completed).

## Traps confirmations

* Fresh-slice launcher version trap: wine re-stamps `CurrentBuild` to **22000** on the prefix's *first*
  boot, after the registry edit; re-applying `26100` + `ProductName`/`DisplayVersion` once
  `.update-timestamp` exists makes `launch` succeed. `/etc/machine-id` was also missing in the client
  container (created).
* `HandleTeleNameNpcIdCommand` command order is `.tele name npc id <player> <creatureId>`.
* Cross-map teleports do not complete on this headless client (same-map `$home`/npc teleports do).
* Node 4 = Sentinel Hill, Westfall is the flight-point gained by A in proof 1.
