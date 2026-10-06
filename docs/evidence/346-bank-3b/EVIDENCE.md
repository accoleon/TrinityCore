# Item 346 phase 3b — the Warband Bank auto-deposit path: evidence

Slice `slice346-bank-3b` (branch `slice/slice346-bank-3b`, based on `bots`
`c9d064379b56`, i.e. phase 3a). Build green (`./dev-loop.sh --stack
slice346-bank-3b`), worldserver up, `Missing name` = 0, no new
`DBErrors.log` lines (the single `account_bank|197795|9000001` grep hit is a
pre-existing creature row, `GUID: 99000001`, unrelated).

Client: agent-only headless compositor, `./client.sh slice346-bank-3b launch
--no-harness`, driven with `click`/`key`/`shot`. Every PNG here is a
client-area-exact capture (undecorated 1280x720 at 0,0).

## 1. What was ported, per file (fork `third-party-cores/stefalwow` @ 33d5265bc037)

| file | what |
| --- | --- |
| `Handlers/BankHandler.cpp` | the file-local `TryAutoDepositItem(Player*, BankType, Item*)` helper (fork `:298-333`): picks the tab via `PickAutoDepositTab`, tries it first, then scans every tab in order; each attempt uses `CanAccountBankItem`/`CanBankItem` with `swap=false` and refuses a no-op (`dest.size()==1 && dest[0].pos == item->GetPos()`). `HandleAutoDepositCharacterBank` rewritten to the fork's body (tab-count guard → `EQUIP_ERR_BANK_FULL`, loop over `GetCraftingReagentItemsToDeposit()` via `TryAutoDepositItem(BankType::Character)`). New `HandleAutoDepositAccountBank` (fork `:362-388`): `CanUseBank` → account-tab-count guard → `GetItemsForBankAutoDeposit(BankType::Account, IncludeReagents)` via `TryAutoDepositItem(BankType::Account)`. |
| `Entities/Player/Player.cpp` | `GetItemAutoDepositCategory` (static; fork `:9785-9813`), `AllPriorityFlags` (fork `:9815-9818`), `PickAutoDepositTab` (fork `:9820-9845`), `GetItemsForBankAutoDeposit` (fork `:9851-9880`). The fork's dead `GetWarboundItemsToDeposit` (`:9766-9782`, no caller anywhere in the fork) was deliberately **not** ported. |
| `Entities/Player/Player.h` | the two new declarations + the static. |
| `Server/WorldSession.h` | `HandleAutoDepositAccountBank` declaration. |
| `Server/Protocol/Opcodes.cpp` | `CMSG_AUTO_DEPOSIT_ACCOUNT_BANK` rebound from `STATUS_UNHANDLED / Handle_NULL` (`:198`) to `STATUS_LOGGEDIN, PROCESS_THREADUNSAFE, &WorldSession::HandleAutoDepositAccountBank`, matching the fork's `Opcodes.cpp:198`. The opcode id (`Opcodes.h:90 = 0x3D02EA`) was already the fork's. |

`AutoDepositAccountBank::Read()` was checked against the fork and left
unchanged — it already matches byte-for-byte (`Bits<1>(IncludeReagents)` then
`GUID Banker`; `Server/Packets/BankPackets.cpp:49-56`).

Non-goals respected: no config key, `HandleSortAccountBankBags` still the
`ItemHandler.cpp` TODO stub, no cross-realm carrier, nothing from phases 4/5.

## 2. The wire path, proven with an ERROR-level probe (reverted; committed tree is probe-free)

This stack runs `Logger.root=5` so the handlers' own `TC_LOG_DEBUG` guards are
invisible in `Server.log`. A temporary `TC_LOG_ERROR("server.loading", …)` at
the top of the new account handler (before `CanUseBank`) plus one inside the
candidate loop printed the parse and the deposit results. Clicking the Warband
Bank frame's **"Deposit All Warbound Items"** button produced:

```
DBGAUTO inbox opcode=0x3D02EA banker=Creature-0-1-0-0-43822-0000000381 includeReagents=true accountTabs=1 charTabs=0
DBGAUTO item entry=197795 bag=100 slot=0 deposited=true
```

* `0x3D02EA` is `CMSG_AUTO_DEPOSIT_ACCOUNT_BANK` — the rebind works and the
  client's button really emits the packet.
* `includeReagents=true`: the frame's "Include tradeable reagents" checkbox is
  checked by default (`CVar bankAutoDepositReagents`), so the parse of the
  leading bit is correct.
* `banker=Creature-0-1-0-0-43822-0000000381` is Thomas Westmill (creature entry
  43822, spawn guid 314003/0x381); `CanUseBank` passed.
* `bag=100 slot=0` is `ACCOUNT_BANK_SLOT_BAG_START + 0` — the item's
  **post-move** position, i.e. inside account-bank Tab 1.

The probe was removed before the commit; `grep -r 'DBGAUTO'` over the tree's
`src/` finds nothing and the final tree rebuilds green.

## 3. Fixture (in the slice's own DB, before the login)

* Character: `Chana` (guid 1, account 1 / battlenetAccountId 1), moved next to
  Thomas Westmill `<Banker>` in the Stormwind Trade District
  (`map=0, zone=1519, x=-8904.07, y=617.5, z=99.6162`).
* Warbound candidate: item_instance guid `9000001`, entry **197795** ("Hoard of
  Draconic Delicacies", DB2 `ItemSparse.Bonding = 8 = BIND_BNET_ACCOUNT`, so
  `Item::IsWarbandBound()` is true), count 5, **`flags = 1`** (soulbound), in
  the backpack at bag 0 slot 39.
* Negative control: an already-soulbound, **non**-account item — guid 10,
  entry 34652 ("Acherus Knight's Hood", `Bonding = 1`, `flags = 1`), bag 0
  slot 0 — plus the rest of Chana's soulbound gear.
* One account-bank tab: `auth.account_bank_tab_settings (1, 0, 'Tab 1')`.

A first attempt put the candidate at bag 0 slot 3 and the worldserver mailed it
back (`... can't be loaded into inventory (Bag …, slot: 3) by reason
20 [EQUIP_ERR_NOT_EQUIPPABLE]`): in this tree slots 0..34 are
equipment/profession slots and `INVENTORY_SLOT_ITEM_START = 35`, so slot 3 is
the shirt slot. Moved to slot 39, it loads cleanly.

## 4. Acceptance: the SQL after `saveall`

```
SELECT * FROM auth.account_bank_item;
battlenetAccountId  bag  slot  item     sourceRealm
1                   0    0     9000001  1          -- the warbound item, in Tab 1

SELECT ci.bag,ci.slot,ci.item FROM character_inventory ci WHERE ci.item=9000001;
(empty)                                            -- and NO per-character position

SELECT ci.bag,ci.slot,ci.item,ii.itemEntry,ii.flags
  FROM character_inventory ci JOIN item_instance ii ON ii.guid=ci.item
  WHERE ci.guid=1 AND ci.item=10;
bag  slot  item  itemEntry  flags
0    0     10    34652      1                      -- control: unmoved, still soulbound

SELECT guid,itemEntry,owner_guid,count,flags FROM item_instance WHERE guid=9000001;
guid     itemEntry  owner_guid  count  flags
9000001  197795     1           5      1          -- item_instance row kept

SELECT bag,slot,item FROM character_inventory WHERE guid=1 AND slot>=100;
bag  slot  item
0    100   822454                                  -- the account-bank tab bag, stable (D2)
```

Because `GetItemsForBankAutoDeposit` only returned **one** item (entry 197795)
in the probe line, the soulbound non-account items were rejected at the
candidate stage, and the bank itself accepted exactly the warbound item.

## 5. Screenshots (client-area-exact 1280x720)

| file | what it shows |
| --- | --- |
| `20261006-083021-backpack-before.png` | Warband Bank closed; the warbound candidate stacked 5 in Chana's backpack (right) |
| `20261006-083038-warband-tab-2.png` | Warband Bank **Tab 1 open and empty**; "Deposit All Warbound Items" visible; the stack of 5 still in the backpack; "Include tradeable reagents" checked |
| `20261006-083049-after-deposit-2.png` | after the click: the item is in **Tab 1 slot 0** and gone from the backpack |

## 6. Not proven / left as-is

* `HandleSortAccountBankBags` is still the `ItemHandler.cpp` TODO stub (as
  instructed).
* The `DisableAutoSort` ("Cleanup: Ignore this tab") opt-out and the
  `PickAutoDepositTab` priority-category path were not exercised on screen —
  only a tab with `depositFlags = 0`, which is the generic-fallback branch.
* No cross-realm carrier, no config key, phases 4/5 untouched.

## 7. Environment trap hit (and how long it cost)

The slice's reflinked Wine prefix had never been started; on the first
`launch` wine stamped its own `win11` default and the Burralis launcher refused
with `Unsupported (End of Service) Windows version: Microsoft Windows 11, 22000`
and closed (see `client-state/launcher.log`). Cleared by setting
`CurrentBuild`/`CurrentBuildNumber = 26100` plus `ProductName = Microsoft
Windows 11`, `DisplayVersion = 24H2` on both the 64-bit and `Wow6432Node`
`HKLM\Software\Microsoft\Windows NT\CurrentVersion` keys in
`client-prefix/pfx/system.reg`, then relaunching. Total cost **≈3 minutes** —
almost all of it the first `launch`'s 180 s wait on a launcher that had already
died after 10 s. Slice-local and uncommitted (the prefix is outside the tree);
no repo file was touched.
