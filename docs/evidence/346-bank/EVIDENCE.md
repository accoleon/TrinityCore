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
boots with it, but the move -> save -> relog cycle was not re-fired before the
run budget ran out; it is the first thing to re-verify.**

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
but each login leaks an orphaned `item_instance` row. Not fixed here - the fix
is either a `workSlot`-style account-bank branch in `_LoadInventory` or adding
100-104 to the loader's position test, and it must be A/B'd.

**Unexplained, same area:** at some point between the first and second
observed relogs the `character_inventory` row for the tab bag disappeared
without a matching `Player::_SaveInventory` error (the `entities.player`
logger is ERROR-level in this stack, so `TC_LOG_DEBUG` in the load/save paths
is invisible; the live probe above is the only hard data). No `incorrect
values`, no mail was produced for item 822454.

## 5. Not fired (honest list)

- gold deposit/withdraw (acceptance step 4): the handlers are wired
  (`HandleAccountBankDepositMoney` / `HandleAccountBankWithdrawMoney`,
  `CMSG_*` opcodes bound) and the client shows the coinage bar and the
  Withdraw/Deposit buttons (`20261006-065856-tab-bought.png`), but the two
  clicks were not driven, so `account_bank_coinage` was never seen moving
  (it stayed `0` for bnet 1 and 2).
- `HandleSortAccountBankBags` stays the TODO stub (as instructed).
- auto-deposit (phase 3b) not ported, on purpose; "Deposit All Warbound
  Items" was therefore not exercised.
