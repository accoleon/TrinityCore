# Item 346 phase 5 — warband alt-XP + warbound item binding (slice `slice346-altxp`)

Branch `slice/slice346-altxp`, worktree `stacks/active/slice346-altxp/tree`, base `bots` `b087c688a133`.
Fork reference: `third-party-cores/stefalwow` @ `33d5265bc037` (phase-5 half of `40b6023e5f` + `98ce24bf50`).
No config key, no migration (the port adds no table).

## What was ported

* `CharacterDatabase.{h,cpp}` — `CHAR_SEL_WARBAND_MAX_LEVEL_CHARS`
  (`SELECT COUNT(*) FROM characters WHERE account = ? AND level = ? AND guid != ? AND deleteDate IS NULL`).
* `Handlers/CharacterHandler.cpp` — the query queued into the login holder, after the taxi-mask query.
* `Entities/Player/Player.{h,cpp}` — `PLAYER_LOGIN_QUERY_LOAD_WARBAND_MAX_LEVEL_COUNT`, the load in
  `LoadFromDB` (`min(count, 5)`), `GetWarbandMaxLevelCharCount()`, `_warbandMaxLevelCharCount`.
* `Entities/Player/KillRewarder.cpp` + `Player::GetQuestXPReward` — `if (altCount) xp += xp * altCount * 5 / 100;`.
* `Entities/Item/Item.{h,cpp}` — `Item::ConvertToSoulbound()` (the fork's definition) and
  `IsBindedNotWith` now uses `IsAccountBound()` (fork parity; `IsBoundAccountWide()` before).
* `Player::VisualizeItem` — the fork's equip-time block: account-bound bondings `SetBinding(true)`, and
  `BIND_BNET_ACCOUNT_UNTIL_EQUIPPED` calls `ConvertToSoulbound()` (the fork's only caller of it).
* `Handlers/MailHandler.cpp` — warbound counts as account-bound in the faction exemption (`:166`), and
  the `EQUIP_ERR_NOT_SAME_ACCOUNT` gate covers warbound (`:218-220`).
* `Handlers/TradeHandler.cpp` — warbound items cannot be traded to other players
  (`TRADE_STATUS_NOT_ON_TAPLIST`, fork `:765-769`).

Build green (`build: 15s`), bots online, boot log grep `Missing name|DBErrors|ERROR` = **0**; no migration
was needed so `Applying update` does not appear. The committed tree is **probe-free**.

## A. Alt-XP — proven from the running server

A temporary ERROR probe (`WARBANDPROBE`) was added to `KillRewarder::_RewardXP` and `Player::LoadFromDB`,
built, exercised, then reverted (the committed tree has no probe). Verbatim lines from the slice's
`logs/worldserver/Server.log`, all from the running binary:

```
WARBANDPROBE login Trailbot acct=4 alt=0
WARBANDPROBE login Trailbot acct=4 alt=1
WARBANDPROBE login Trailbot acct=4 alt=5
WARBANDPROBE kill Trailbot acct=4 alt=1 plvl=30 vlvl=30 xpBefore=17 xpAfter=17
WARBANDPROBE kill Trailbot acct=4 alt=5 plvl=30 vlvl=30 xpBefore=17 xpAfter=21
WARBANDPROBE kill Furybot acct=5 alt=0 plvl=34 vlvl=34 xpBefore=19 xpAfter=19
WARBANDPROBE kill Levelbot acct=6 alt=0 plvl=35 vlvl=35 xpBefore=19 xpAfter=19
```

Fixture driving the flip (all in the slice's own `characters` DB, only rows for bot account 4):

```
-- 0 -> 1  : one level-90 row added for account 4
INSERT INTO characters (guid,account,name,slot,race,class,gender,level,xp,money,inventorySlots,
  position_x,position_y,position_z,map,zone,taximask,createTime,online,logout_time)
  VALUES (9001,4,'Wbmaxlevel',1,1,1,0,90,0,0,16,-8831.31,555.593,95.4215,0,1519,'0',0,0,0);
-- 1 -> 5  : five more, then the login query counts 6 and the load clamps to 5
SELECT COUNT(*) AS acct4_at_90 FROM characters WHERE account=4 AND level=90;   -- 6
```

`alt` is `_warbandMaxLevelCharCount`, printed by the probe from `player->GetWarbandMaxLevelCharCount()`.
The arithmetic is exactly the fork's, 5 % per max-level character clamped to 5 (25 %):

| account state | alt | xpBefore | expected `xp + xp*alt*5/100` | xpAfter observed |
|---|---|---|---|---|
| account 5, no level-90 | 0 | 19 | 19 + 0 | **19** |
| account 4, one level-90 | 1 | 17 | 17 + `17*1*5/100` = 17 + 0 | **17** |
| account 4, six level-90 rows (clamped) | 5 | 17 | 17 + `17*5*5/100` = 17 + 4 | **21** |

Two of the same bot's kills are the clean pair: **same player level (30), same victim level (30), same
base 17**, and only the account's roster changed between them (`alt=1` → `17`, `alt=5` → `21`). The
account scoping is the query's `WHERE account = ?`, and the clamp is visible in `alt=5` for six rows.

Fork fidelity note (deliberate): the fork's active statement compares `account` but its
`CharacterHandler` binds `m_battlenetAccountId`; its `battlenetAccount` variant is commented out and
neither the fork's nor this tree's `characters` table has that column. This port binds `m_accountId`,
the column the predicate actually compares — the same value for a normal (1 game account per bnet
account) user, without the fork's id conflation. `SQL: SELECT COUNT(*) ... WHERE account = 4` returns
the 6 rows; the fork's binding would have counted account 1's roster for a bnet-2 bot.

## B. Warbound item binding — ported, **not driven on the client**

`Item::IsWarbandBound()` (already in from 3a) accepts `ItemSparse.Bonding = 8 = BIND_BNET_ACCOUNT`;
`wow_db2 item 197795` confirms the fixture:

```
id 197795  Display "Hoard of Draconic Delicacies"  Bonding 8  ...  (BIND_BNET_ACCOUNT)
```

So the port's `IsWarbandBound()` returns true for 197795 and the Mail/Trade gates apply to it. **What the
fork does (read from `33d5265bc037`, not assumed):**
* Mail does **not** convert a warbound item; it *gates*. A warbound item is exempt from the faction
  check (`:166`) and, **when soulbound**, may only be mailed inside the same battle.net account
  (`:218-220`, else `EQUIP_ERR_NOT_SAME_ACCOUNT`).
* Trade *refuses* warbound items (`:765-769`, `TRADE_STATUS_NOT_ON_TAPLIST`).
* `ConvertToSoulbound()` runs only on **equip** (`Player::VisualizeItem`, fork `Player.cpp:12348`) and
  only for `BIND_BNET_ACCOUNT_UNTIL_EQUIPPED` (bonding 9); it sets `ITEM_FIELD_FLAG_SOULBOUND` +
  `ITEM_FIELD_FLAG_CONVERTED_WARBOUND`. A `BIND_BNET_ACCOUNT` (8) item never converts.

**Not verified:** no mail/trade round trip was executed, so there is no `item_instance`/`mail_items`
before/after, no screenshot of a mail window, and the equip-time conversion was not fired. The reason is
the client state below; the port itself compiles and is exercised only to the extent that
`IsWarbandBound`/`IsAccountBound` are reached by the built code.

## Client observations (and the traps that cost the time)

* Wine-prefix trap (expected): on the first boot wine re-stamped `CurrentBuild`/`CurrentBuildNumber` to
  `22000`; the launcher refused with `Unsupported (End of Service) Windows version: Microsoft Windows 11,
  22000`. Fixed slice-locally in `client-prefix/pfx/system.reg` (`CurrentBuild`/`CurrentBuildNumber`
  `26100`, `ProductName` `Microsoft Windows 11`, `DisplayVersion` `24H2`, both
  `HKLM\Software\Microsoft\Windows NT\CurrentVersion` and `…\Wow6432Node\…`).
* `/etc/machine-id` was missing in the client container; the launcher died with
  `Failed to open /etc/machine-id` until it was created (the phase-4 note, still live).
* The client then reached the character list and entered the world as **Rayna** (guid 8, level 10,
  Warrior, map 0, Westfall), took keyboard input (`c` opened the character pane), and once targeted a
  **Coyote (level 13)** with `/run TargetNearestEnemy()` (`screens/…-target.png`). After a `/camp` →
  relog (needed to re-run the login query) `/target Coyote` and `TargetNearestEnemy()` found nothing and
  the frame went dark/snowy, so the GM `.damage` kill could not be delivered; `console ".tele name Rayna
  x y z"` is not valid syntax (the parser wants `$home` or a `$`-led location; there is no `.tele name
  <name> x y z` form), and `.npc add 834` produced spawn `307026` but no target lock was reachable.
* Because of that, the alt-XP proof was taken from the server process (probe) rather than the client, and
  B was not driven at all.

## Screenshots (`screens/`, 1280x720)

* `…-rayna-select.png` — the warband character list with **Rayna** selected (level 10) before entering.
* `…-coyote-target.png` — Rayna in Westfall with **Coyote** targeted (the one client kill attempt).

## What was NOT proven

1. No `characters.xp` **column** delta: the numbers above are the probe's in-code `xpBefore`/`xpAfter`
   (the same values `GiveXP` receives), not a before/after `SELECT xp`.
2. No quest-XP path (the `GetQuestXPReward` hook is ported but not fired).
3. No warbound mail/trade round trip, no `item_instance.flags` before/after, no equip conversion.
