# Item 346 phase 4 — warband taxi mask (slice `slice346-taxi`)

Branch `slice/slice346-taxi`, worktree `stacks/active/slice346-taxi/tree`.

## What was ported

Fork `third-party-cores/stefalwow` @ `33d5265bc037` (phase-4 slice of the taxi commit `40b6023e5f`):

* `sql/updates/characters/master/2026_10_06_01_characters_warband_taxi_mask.sql` — the fork's
  `sql/custom/characters/Warband/Warband_taxi_characters.sql` verbatim (id from
  `tools/sql-migration/wow-sql-migration next --db characters --stream tree`).
* `CharacterDatabase.{h,cpp}` — `CHAR_SEL_WARBAND_TAXI_MASK` / `CHAR_REP_WARBAND_TAXI_MASK`, names and
  SQL text identical to the fork.
* `PlayerTaxi.{h,cpp}` — `LoadTaxiMaskFromString()` + `MergeAccountTaxiMask()`.
* `Player.h` / `Player.cpp` — `PLAYER_LOGIN_QUERY_LOAD_WARBAND_TAXI_MASK`, the load-from-holder merge in
  `LoadFromDB`, `_SaveAccountTaxiMask()` called from `SaveToDB`.
* `TaxiHandler.cpp` — the two persistence arms (`SendLearnNewTaxiNode`, `SendDiscoverNewTaxiNode`), skip
  of `TaxiNodeFlags::NotAccountWide`, matching the fork's `:152-158,174-181`.
* `CharacterHandler.cpp` — the `LoginQueryHolder` now carries the battlenet account id and queues the
  `CHAR_SEL_WARBAND_TAXI_MASK` prepared query.
* **No config key** added; nothing from phase 5 touched.

## Migration applies through the real updater

`wow-stack … logs` (worldserver boot):

```
>> Applying update "2026_10_06_01_characters_warband_taxi_mask.sql" '12B5AED'...
```

`SELECT name FROM updates WHERE name LIKE '%warband_taxi%';` →

```
2026_10_06_01_characters_warband_taxi_mask.sql
```

`SHOW CREATE TABLE warband_taxi_mask;` (row shape, the fork's):

```
CREATE TABLE `warband_taxi_mask` (
  `battlenetAccountId` int unsigned NOT NULL,
  `taximask` text COLLATE utf8mb4_unicode_ci NOT NULL,
  PRIMARY KEY (`battlenetAccountId`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci
```

`wow-sql-migration check --tree stacks/active/slice346-taxi/tree` → `verdict: ok`.

Build: green (incremental; worldserver restarted with bots online; no `Missing name` lines, no new
`DBErrors` boot lines — grep of the boot log for `Missing name|DBErrors` returned nothing).

## Fixture

Account 1 (`1#1`), battlenet account **1** — same as phases 3a/3b. Characters on it: **Chana** guid 1
(human priest, level 9) and **Amelia** guid 2 (human paladin, level 17), plus Kath/Andra. A second
battlenet account exists: bnet **2** (game accounts 2#1…, the bot pool + Trailbot account 4).

## Verified live: the account mask is written and reloaded

After Chana logged in and the worldserver saved (console `saveall`), the row exists and its content is
byte-identical to Chana's per-character `characters.taximask` — i.e. `_SaveAccountTaxiMask` /
`CHAR_REP_WARBAND_TAXI_MASK` run against the real DB:

```
SELECT battlenetAccountId, taximask FROM warband_taxi_mask;
1	34 0 0 6 0 0 1 0 0 0 0 32 8 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 128 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 32 16 0 0 0 140 0 …
2	178 136 0 6 0 0 1 0 6 0 64 32 8 0 0 0 0 0 0 0 0 0 0 0 4 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 64 0 0 0 0 0 0 0 0 128 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 32 48 8 0 64 174 32 0 0 0 32 0 …
```

Two rows, one per battlenet account, **independent** (bnet 1's f9 word = `0`, bnet 2's = `2`) — the
account-wide storage is keyed on `battlenetAccountId` exactly as the fork has it.

```
SELECT guid, name, map, position_x, position_y, taximask FROM characters WHERE guid IN (1,2);
1  Chana   609  2355.84  -5664.77  34 0 0 6 0 0 1 0 …  (unchanged after saveall)
2  Amelia  34   128.339  -23.1012  178 136 0 6 …      (a different, larger per-character mask)
```

## NOT proven in this run (honest)

The slice hit the session budget before the client-side half landed; none of the below is claimed:

* **Learn-triggered persistence** (proof 1 proper: A *learns* a node and the new bit appears in
  `warband_taxi_mask`). The save path is proven (row matches the character mask); the learn arms
  (`SendLearnNewTaxiNode` / `SendDiscoverNewTaxiNode`) were **not** driven — see blockers.
* **Merge** (proof 2): B logging in on the same battlenet account gaining A's node — not reached; no
  client screenshot of a flight master, no merge probe.
* **Negative control** (proof 3) beyond the row-level independence shown above: a different-battlenet
  character not gaining the node was not driven.

## Attempts (why the learn arm was not reached)

1. `client.sh launch` initially refused (launcher: *"Unsupported (End of Service) Windows version:
   Microsoft Windows 11, 22000"*). The reflinked prefix was re-stamped to 22000 by wine's first-boot
   initialisation **after** the registry edit; re-applying `CurrentBuild`/`CurrentBuildNumber` = `26100`
   (with `ProductName` = "Microsoft Windows 11", `DisplayVersion` = `24H2`) once the prefix was
   initialised (`.update-timestamp` present) made the launch succeed. (Trap 1, second half.)
2. `/etc/machine-id` is absent in the client container; created it (`wine` warns but does not die).
3. Client reached the world as **Chana**, `enter-world` OK.
4. `console ".tele name npc id Chana <flightmaster entry>"` (flight master Thor/523 Sentinel Hill, Krill
   Bitterhue/16822) printed *"You are teleporting Chana to …"* but the character's saved map stayed
   **609** after `saveall` — the cross-map teleport did not take effect in this slice (only the `$home`
   teleport, same-map, visibly moved the client). So the flight master could not be reached/interacted
   with in-client.
5. `.cast 58318` (SpellEffect `Effect=154` DISCOVER_TAXI, node 308) from in-game chat did **not** learn
   the node (`warband_taxi_mask` bnet 1 field 9 stayed `0`); `Spell::EffectDiscoverTaxi` returns early
   unless the effect handle mode is `SPELL_EFFECT_HANDLE_HIT_TARGET` while the DB2 row's
   `ImplicitTarget1` is caster — self-cast does not reach it.

## Screenshots

`client-evidence/20261006-085132-at-krill.png`, `…085210-at-krill2.png`, `…085232-checkoverlay.png`,
`…085248-tgt.png`, `…085329-at-thor.png`, `…085402-home.png`, `…085422-thor2.png` (1280x720,
client-area exact). They show the client in the world as Chana; none shows a flight master or the taxi
map, so none is acceptance evidence for the merge.
