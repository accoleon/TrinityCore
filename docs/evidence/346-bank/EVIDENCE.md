# Item 346 phase 3a - Warband Bank core: evidence

Slice `slice346-bank-core` (branch `slice/slice346-bank-core`, worktree
`stacks/active/slice346-bank-core/tree`). Build green (`./dev-loop.sh --stack
slice346-bank-core`), worldserver up, no `Missing name` flood, no
`Unknown column` / `doesn't exist`.

Client: agent-only headless compositor, `./client.sh slice346-bank-core
launch --no-harness`, driven with `click`/`key`/`shot`. All PNGs in this
directory are client-area-exact captures (undecorated 1280x720 at 0,0).

## 1. What was ported, per file

Everything below is the map's section 4 order; "verbatim" = the fork's code
from `item346-phase3-map.md` section 2, ours on the same lines as the fork's.

| file | what |
| --- | --- |
| `sql/updates/auth/master/2026_10_06_02_auth_warband_bank.sql` | `account_bank_tab_settings` (PK bnet,tabId), `account_bank_item` (PK bnet,bag,slot + item index), `account_bank_coinage` (PK bnet). Id allocated with `wow-sql-migration next --db auth --stream tree` |
| `sql/updates/world/master/2026_10_06_01_world_warband_bank_npcflag.sql` | `creature_template_npcflag`/`creature_template`: `npcflag = npcflag \| 0x4` where `npcflag & 0x20000` (UNIT_NPC_FLAG_ACCOUNT_BANKER). Id allocated with `--db world` |
| `src/server/database/Database/Implementation/LoginDatabase.{h,cpp}` | `LOGIN_SEL/REP/DEL_ACCOUNT_BANK_*` prepared statements (map 2.1) |
| `src/server/database/Database/Implementation/CharacterDatabase.{h,cpp}` | `CHAR_SEL_ACCOUNT_BANK_ITEM`, `CHAR_SEL_ACCOUNT_BANK_TAB_SETTINGS`, `CHAR_SEL_ACCOUNT_BANK_COINAGE` + `GetAccountBankItemsQuery()` (map 2.2) |
| `src/server/game/Entities/Item/Item.{h,cpp}` | `IsWarbandBound` / `IsAccountBound` + `CanAccountBankItem` predicates (map 2.11, the only phase-4/5 spill-over) |
| `src/server/game/Entities/Item/ItemTemplate.h` | `ITEM_FLAG_ACCOUNT_BOUND` constant |
| `src/server/game/Entities/Player/Player.{h,cpp}` | `_LoadAccountBankItems`, `_SaveAccountBankTabSettings`, `_SaveAccountBankItems`, `_SaveAccountBankCoinage`, the tab-count/settings/coinage accessors, `CanAccountBankItem`, `IsAccountBankPos`, the `_SaveInventory` guard, the login call site (`_LoadInventory` -> `_LoadAccountBankItems` -> `UpdateItemDuration`, tab-bag pre-creation loop before the item loop) |
| `src/server/game/Handlers/BankHandler.cpp` | `HandleBankerActivateOpcode` AccountBanker branch, `HandleAutoBankItemOpcode` Account branch, `HandleAutoStoreBankItemOpcode` account->inventory branch, `HandleBuyBankTab` Account branch, `HandleAccountBankDepositMoney` / `HandleAccountBankWithdrawMoney` (map 2.6) |
| `src/server/game/Server/Packets/BankPackets.{h,cpp}` | the account-bank packet classes (incl. the inert `AutoDepositAccountBank`) |
| `src/server/game/Server/Protocol/Opcodes.cpp` | `CMSG_ACCOUNT_BANK_DEPOSIT_MONEY` / `CMSG_ACCOUNT_BANK_WITHDRAW_MONEY` bound to the two handlers instead of `STATUS_UNHANDLED` |
| `src/server/game/Server/WorldSession.{h,cpp}`, `World.{h,cpp}` | the account-bank inventory lock (`IsAccountInventoryLockAcquired`, `PLAYER_LOCAL_FLAG_HAS_ACCOUNT_BANK_LOCK` released at logout) |
| `src/server/game/Entities/Object/Updates/UpdateFields.cpp` | `AccountBankCoinage` update-field plumbing |
| non-goals respected | no auto-deposit handler, no `HandleSortAccountBankBags` implementation, no cross-realm carrier, no config key, no addon |

## 2. The migration applies

```
wow-sql-migration next --db auth --stream tree   -> 2026_10_06_02_auth_<slug>.sql
wow-sql-migration next --db world --stream tree  -> 2026_10_06_01_world_<slug>.sql
```
Boot log (`op=logs grep="Applying update"`): `Applying update "2026_10_06_02_auth_warband_bank.sql"`,
`Applying update "2026_10_06_01_world_warband_bank_npcflag.sql"`.
`SELECT` on the three auth tables succeeds and the updater's own `updates`
row is present; `SELECT COUNT(*) FROM creature_template WHERE npcflag & 0x4`
grew by 3 for this slice's world DB (three templates already carried 0x4).

## 3. The four numbered acceptance steps

**1. the banker offers the Warband Bank and the frame opens** -
`20261006-065821-bank-open-2.png` (bank frame, "Bank"/"Warband Bank" tabs),
`20261006-065829-warband-bank-tab.png` (Warband Bank tab: *"The Warband Bank
offers storage that is shared with all members of your Warband. Do you wish
to purchase this tab?"*). Character at Kirsten Westmill `<Banker>`, Trade
District.

**2. buy tab 1** - purchase confirm `20261006-065844-tab-purchased.png`
(*"Do you want to purchase a Bank tab for: 1,000"*), bought
`20261006-065856-tab-bought.png` (empty Tab 1 grid, coinage bar, "Deposit All
Warbound Items"). After `saveall`:

```
SELECT * FROM auth.account_bank_tab_settings;
battlenetAccountId  tabId  name   icon  description  depositFlags
1                   0      Tab 1
SELECT guid,name,money FROM characters.characters WHERE guid=1;
guid  name   money
1     Chana  190000000        -- was 200000000 before the purchase (1,000g)
```

**3. move one item into the bank** - right-clicked item 41751 (bag 0 slot 35,
count 10) in the backpack; the client sent `CMSG_AUTOBANK_ITEM`
(`BankType::Account`) and the item landed in Tab 1 slot 0
(`20261006-065934-after-rightclick-item.png`). After `saveall`:

```
SELECT * FROM auth.account_bank_item;
battlenetAccountId  bag  slot  item  sourceRealm
1                   0    0     34    1
SELECT guid,itemEntry,count FROM characters.item_instance WHERE guid=34;
guid  itemEntry  count
34    41751      10          -- item_instance row kept, as required
```

**4. relog** - the item is in the bank after the relog
(`20261006-070102-relog-bank-open.png`, `20261006-070118-relog-bank-open2.png`).

## 4. Defects found (both fork-inherited; the map's "verbatim" code is wrong here)

**D1 - a moved item keeps its `character_inventory` row, so it loads twice.**
`_SaveInventory` (map 2.9, fork `Player.cpp:21890-21918`, ours `:21474-21495`)
*skips* the per-character position write for items inside an account-bank tab
bag. That is right for a brand-new item, but an item **moved** from the
backpack into the bank still carries the row of its old slot, and the row is
never deleted. `_LoadInventory` runs before `_LoadAccountBankItems`, so the
next login loads the item into the backpack *and* into the bank.
Observed after a relog with the unmodified guard:

```
SELECT ci.bag,ci.slot,ci.item,ii.itemEntry FROM character_inventory ci
  JOIN item_instance ii ON ii.guid=ci.item WHERE ci.item=34;
bag  slot  item  itemEntry
0    35    34    41751        -- the stale backpack row
SELECT * FROM auth.account_bank_item;
1    0     0     34   1       -- same item, also account-banked
```
and the item is visible in the backpack *and* in Tab 1
(`20261006-070145-relog-bags-only.png` vs `20261006-070118-relog-bank-open2.png`).

Fix applied in this branch (`Player.cpp::_SaveInventory`): for an account-bank
item emit `CHAR_DEL_CHAR_INVENTORY_BY_ITEM` instead of skipping the write, so
the item can never hold a per-character position. The tab bag itself has no
container (`_StoreItem` sets `SetContainer(nullptr)` for `INVENTORY_SLOT_BAG_0`
slots) so it is untouched by this branch. **This fix compiles and the server
boots with it, and was re-fired and verified on 2026-10-06 07:25 (see
"Session 2 re-fire" below).**

**D2 - the tab bag is never restored from `character_inventory`.**
`_LoadInventory`'s not-in-bag branch handles a row only when
`IsInventoryPos`, `IsEquipmentPos` or `IsBankPos` matches. None of them covers
slots 100-104: `IsBankPos` (`Player.cpp:9719`) stops at
`BANK_SLOT_BAG_START..BANK_SLOT_BAG_END` (63..69) and `IsInventoryPos` /
`IsEquipmentPos` end at `INVENTORY_SLOT_ITEM_END` (63) / `PROFESSION_SLOT_END`
(30). So the tab-bag row is orphaned and `_LoadAccountBankItems`'s pre-creation
loop makes a fresh bag every login. Verified with an ERROR-level probe:

```
DBG_ACCTAB tab 0 bagSlot 100 bagfound false bagguid none bagcontainer -2
```
(the row `character_inventory (guid=1, bag=0, slot=100, item=822454)` existed
before that login and is gone after it, while `item_instance 822454`
(entry 208392) survives unattached). The tab bag therefore has no stable
identity across logins; the bank still works because the bag is re-created,
but each login leaks an orphaned `item_instance` row. **Fixed in
`623e1ede45`** (an account-bank-tab-bag branch in `_LoadInventory`); re-fired
and verified on 2026-10-06 07:26 (see "Session 2 re-fire" below).

**Unexplained, same area:** at some point between the first and second
observed relogs the `character_inventory` row for the tab bag disappeared
without a matching `Player::_SaveInventory` error (the `entities.player`
logger is ERROR-level in this stack, so `TC_LOG_DEBUG` in the load/save paths
is invisible; the live probe above is the only hard data). No `incorrect
values`, no mail was produced for item 822454.

## 5. Not fired (honest list)

- gold deposit/withdraw (acceptance step 4): **frame driven, movement not
  observed.** Both directions were driven through the client's own popup this
  session:
  * the popup is reached by clicking `Deposit` in the warband money row
    (`20261006-072839-r2-dep0.png` -> "Amount to deposit:"), then the gold
    coin (`20261006-072854-r2-amount1.png`, the box then reads `1`) then
    `Accept` (`20261006-072858-r2-deposited.png`);
  * the panel's coinage display *does* follow the server:
    `UPDATE auth.account_bank_coinage SET coinage=10000 WHERE battlenetAccountId=1`
    then relog makes the money row render `1 0 0` with `Withdraw` enabled and
    `Deposit` greyed (`20261006-073109-r2-withdrawn.png`);
  * but neither direction moved anything. After the deposit drive the coinage
    read back `0` after a logout save and `money` stayed `190000000`; after
    the withdraw drive the client still showed `19,000` and the panel `1 0 0`.
  * Both handlers are wired and identical to the fork's
    (`BankHandler.cpp:327-372`, `Opcodes.cpp:152-153`, ids `0x3D02E0` /
    `0x3D02E1` equal to the fork's `Opcodes.h:44-45`), `CanUseBank` passes for
    Thomas Westmill (he carries `0x4`), and the same panel's other opcodes
    work (tab purchase, `CMSG_AUTOBANK_ITEM`). Cause not isolated within the
    budget: either the client's `Accept` does not emit the packet, or the guid
    it sends makes `CanUseBank` fail - both handlers fail identically, which
    fits a shared guid/guard. Separating the two needs a one-line ERROR probe
    at the top of each handler (the `network` logger is at its default level,
    so the existing `TC_LOG_DEBUG` guards are invisible in `Server.log`).
- `HandleSortAccountBankBags` stays the TODO stub (as instructed).
- auto-deposit (phase 3b) not ported, on purpose; "Deposit All Warbound
  Items" was therefore not exercised.

## 6. Session 2 re-fire (2026-10-06 07:2x) - D1 and D2 verified live

Fresh character state: Chana seeded next to Thomas Westmill `<Banker>` in the
Stormwind Trade District (`UPDATE characters SET map=0, zone=1519,
position_x=-8904.07, position_y=617.0, position_z=99.6162, orientation=0`).
Tab 1 bought through the UI (`20261006-072452-r2-tabbought.png`, money
`200000000 -> 190000000`), then item 41751 (count 10) right-clicked into
Tab 1 slot 0 (`20261006-072505-r2-itemmoved.png`).

After the logout save (D1 - no stale per-character row for a banked item):

```
SELECT bag,slot,item FROM character_inventory WHERE guid=1 AND slot>=100;
bag  slot  item
0    100   822454            -- the tab bag, normal path
SELECT ci.bag,ci.slot,ci.item FROM character_inventory ci WHERE ci.item=34;
(empty)                      -- the moved item holds NO per-character position
SELECT * FROM auth.account_bank_item;
battlenetAccountId  bag  slot  item  sourceRealm
1                   0    0     34    1
SELECT guid,itemEntry,count FROM item_instance WHERE itemEntry IN (41751,208392);
guid  itemEntry  count
34    41751      10          -- the item row survives
822454 208392    1
```

After the relog (`enter-world`) and reopening the bank
(`20261006-072601-r2-relog-bank.png` - item 10 in Tab 1, backpack slot empty):

```
SELECT bag,slot,item FROM character_inventory WHERE guid=1 AND slot>=100;
bag  slot  item
0    100   822454            -- D2: SAME bag guid restored, not re-created
SELECT COUNT(*) AS bag_item_instances FROM item_instance WHERE itemEntry=208392;
bag_item_instances
1                            -- no orphaned tab-bag item row per login
SELECT ci.bag,ci.slot,ci.item FROM character_inventory ci WHERE ci.item=34;
(empty)                      -- D1: still no backpack row, so it cannot double-load
SELECT * FROM auth.account_bank_item;
1    0    0    34    1       -- exactly one copy, in the bank
```

Both defects are therefore fixed and re-verified end to end; the build running
this is `623e1ede45` plus the uncommitted EVIDENCE.md/PNG update.

## 7. Session 3 (2026-10-06 07:4x-07:5x) - acceptance step 4 (account gold) WORKS; the opcodes were never silent

**Verdict: the two money opcodes work end to end, driven from the client's own
Warband Bank money row.** `auth.account_bank_coinage` 0 -> 10000 -> 0 with
`characters.money` 190000000 -> 189990000 -> 190000000 (and, in the same
session, a 0 -> 100000000 -> 0 cycle with `characters.money`
190000000 -> 90000000 -> 190000000). The wire layout `Banker` then `Money` of
`AccountBankDepositMoney::Read()` / `AccountBankWithdrawMoney::Read()` is now
**verified against this 12.1.0.69933 client for the first time** (both forks
only asserted it).

### 7.1 Why session 2 saw nothing: the coin icons do not set an amount

The "Amount to deposit:" / "Amount to withdraw:" popup shows **one edit box and
three coin icons**. The icons are a *denomination selector* (gold / silver /
copper), not a value: clicking the gold coin only highlights the gold column.
Session 2 clicked the gold coin and then `Accept` with an **empty** box - their
own `20261006-072854-r2-amount1.png`, zoomed on the box, shows the field empty
with a caret (the note "the box then reads `1`" in section 5 was a misread).
With an empty box the client sends nothing, so nothing moved and the handlers
looked silent.

The working gesture is: click `Deposit` (or `Withdraw`), **click into the box
and type the amount** (`client.sh <slice> exec keyinject type <digits>`, i.e.
without the chat-opening Return that `client.sh type` wraps around the text),
then `Accept`. The selected coin column is the unit: with the gold column
selected, `10000` deposits **10,000 gold** (100,000,000 copper) and `1`
deposits 1 gold (10,000 copper) - which is exactly the `10000` of acceptance
step 4.

### 7.2 Probes used (and reverted; the commit is probe-free)

Three ERROR-level probes, because this stack runs the root logger at level 5
(`Logger.root=5,Console Server`) so every `TC_LOG_DEBUG` guard in the two
handlers is invisible in `Server.log`:

(a) `Opcodes.cpp::CallHandlerWrapper` / `WorldSession::Update` - a file-local
    `DbGLogInboundOpcode(uint32 opcode, uint32 size)` logging every inbound
    opcode once per process (`first=true`) plus every repeat inside
    `0x3D02C0..0x3D0320`, called right after
    `ClientOpcodeHandler const* opHandle = opcodeTable[opcode];` in
    `WorldSession::Update` with `uint32(packet->wpos())` as the size.
(b) the top of both money handlers - printed the *parsed* `Banker`, `Money`,
    the `CanUseBank` result and the interaction source guid:
    `TC_LOG_ERROR("server.loading", "DBGMONEY deposit parsed banker={} money={} canUseBank={} interactionSource={}", ...)`.
(c) `CanUseBank`'s false branch - covered by (b)'s `canUseBank=` field rather
    than a second edit.

No config key was added; the only environment change was slice-local and is not
committed (`stacks/active/<slice>/client-prefix`, see 7.5).

### 7.3 The verbatim log lines (probe-free tree run is identical minus these)

```
DBGOPCODE opcode=0x3E0128 size=13 first=true                  <- CMSG_BUY_ACCOUNT_BANK_TAB (a UI click IS seen)
DBGOPCODE opcode=0x3D02E0 size=20 first=true                  <- CMSG_ACCOUNT_BANK_DEPOSIT_MONEY
DBGMONEY deposit parsed banker=Creature-0-1-0-0-43822-0000000094 money=100000000 canUseBank=true interactionSource=Creature-0-1-0-0-43822-0000000094
DBGOPCODE opcode=0x3D02E1 size=20 first=true                  <- CMSG_ACCOUNT_BANK_WITHDRAW_MONEY
DBGMONEY withdraw parsed banker=Creature-0-1-0-0-43822-0000000094 money=100000000 canUseBank=true interactionSource=Creature-0-1-0-0-43822-0000000094
DBGOPCODE opcode=0x3D02E0 size=20 first=false
DBGMONEY deposit parsed banker=Creature-0-1-0-0-43822-0000000094 money=10000 canUseBank=true interactionSource=Creature-0-1-0-0-43822-0000000094
DBGOPCODE opcode=0x3D02E1 size=20 first=false
DBGMONEY withdraw parsed banker=Creature-0-1-0-0-43822-0000000094 money=10000 canUseBank=true interactionSource=Creature-0-1-0-0-43822-0000000094
```

`banker=Creature-0-1-0-0-43822-0000000094` is Thomas Westmill (creature entry
43822, spawn guid 314003, `npcflag = 131077 = 0x20005`), and
`interactionSource` is the *same* guid - so the guid the client sends, the
guid the action was started on and `CanUseBank`'s lookup all agree. `size=20`
for a packet whose `Read()` consumes 8 + 8 = 16 bytes: four trailing bytes go
unread (`LogUnprocessedTail` reports that at DEBUG, i.e. invisibly here). The
handlers never consult them and every field this port needs parses correctly,
so it is an observation, not a defect.

### 7.4 SQL before/after (each row is one UI gesture, `saveall` then read)

```
SELECT guid,name,money FROM characters.characters WHERE guid=1;
guid  name   money
1     Chana  190000000                 -- seeded fixture, 19,000g
1     Chana  90000000                  -- after deposit "10000" in the GOLD column (10,000g)
1     Chana  190000000                 -- after withdraw "10000" in the GOLD column
1     Chana  189990000                 -- after deposit "1" in the GOLD column (1g = 10000c)
1     Chana  190000000                 -- after withdraw "1" in the GOLD column

SELECT * FROM auth.account_bank_coinage;
battlenetAccountId  coinage
1                   0                 -- seeded
1                   100000000         -- after the 10,000g deposit
1                   0                 -- after the 10,000g withdraw
1                   10000             -- after the 1g deposit      <- acceptance step 4's 10000
1                   0                 -- after the 1g withdraw
```

`account_bank_coinage` is written by the handler itself; `characters.money` is
read after `saveall`. The coinage panel's own render follows the same numbers:
the row reads `1 0 0` (screenshots `20261006-075457-dep4.png`), `0`
(`20261006-075518-wd4.png`), and `10,000 0 0`
(`20261006-075327-acc2.png`).

### 7.5 Screenshots committed with this section (client-area-exact 1280x720)

| file | what it proves |
| --- | --- |
| `20261006-075124-i2.png` | the Warband Bank frame open (via `SHIFT-I` = `INTERACTTARGET` on Thomas Westmill) |
| `20261006-075319-amt2.png` | "Amount to deposit:" with `10000` **typed into the box** (gold column selected) |
| `20261006-075327-acc2.png` | after `Accept`: the warband money row reads `10,000 0 0`, `Withdraw` enabled |
| `20261006-075410-wd1.png` | "Amount to withdraw:" with `10000` typed |
| `20261006-075419-wd2.png` | after `Accept`: the row is back to `0`, `Deposit` enabled |
| `20261006-075447-dep3.png` | "Amount to deposit:" with `1` typed |
| `20261006-075457-dep4.png` | after `Accept`: the row reads `1 0 0` (10,000 copper) |
| `20261006-075516-wd3.png` | "Amount to withdraw:" with `1` typed |
| `20261006-075518-wd4.png` | after `Accept`: the row is back to `0` |

### 7.6 Environment trap hit before any of this (and how it was cleared)

`./client.sh <slice> launch` failed for ~3 minutes with the launcher's own words
in `client-state/launcher.log`:

```
Unsupported (End of Service) Windows version: Microsoft Windows 11, 22000
These are the supported Windows versions:
Windows 11: 28000 (26H1), 26200 (25H2), 26100 (24H2)
Windows 10: 19045 (22H2)
Windows 11 LTSC: 26100 (24H2)
Windows 10 LTSC: 19044 (21H2)
Closing in 10 seconds...
```

The Burralis launcher reads the Windows version from the prefix registry
(`HKLM\Software\Microsoft\Windows NT\CurrentVersion`: `ProductName` +
`CurrentBuild`). The slice's reflinked prefix starts at the template's 19045,
but the first `wine` start stamps wine's own default (`win11` -> 22000). It was
cleared in-slice with a host-side edit + `wineserver -k`
(`stacks/active/slice346-bank-core/client-state/fixwin.sh`), which sets
`CurrentBuild`/`CurrentBuildNumber` = 26100, `ProductName` = "Microsoft Windows
11", `DisplayVersion` = "24H2" on both the 64-bit and `Wow6432Node` keys; after
that `launch` reaches the character screen. Both the launcher and the game are
unaffected by driving the client this way. It is a slice/client-image
environment note, **not** a change of this port (no repo file was touched).

### 7.7 Not fired / left as-is

- Phase 3b auto-deposit, `HandleSortAccountBankBags` (still the stub), phase
  4/5 as before - untouched.
- The four probes are removed; `git diff --stat -- src/` on the committed tree
  is empty.
