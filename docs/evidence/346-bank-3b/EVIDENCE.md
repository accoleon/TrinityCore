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

## 8. The `DisableAutoSort` fallback (D3): observed, fixed, re-verified

Slice `slice346-d3` (branch `slice/slice346-d3`, from `bots` `739974e542`), the
base the live stack and the image carry. Character **Chana** (guid 1, account 1,
battlenetAccountId 1), warband banker **Thomas Westmill** (entry 43822,
`Creature-0-1-0-0-43822-0000000381`). Every PNG here is a client-area-exact
1280x720 capture (undecorated at 0,0, `shot` with no `--force`).

### 8.1 Fixture (slice's own DB, before the login)

Verbatim SQL — characters, while Chana was offline:

```sql
UPDATE characters SET map=0, position_x=-8904.07, position_y=617.5, position_z=99.6162, zone=1519, orientation=0 WHERE guid=1;
DELETE FROM item_instance WHERE guid IN (9000001,822454,822455);
INSERT INTO item_instance (guid,itemEntry,owner_guid,count,charges,flags,enchantments,text,bonusListIDs,context) VALUES
 (9000001,197795,1,5,'',1,'','','',0),          -- "Hoard of Draconic Delicacies", Bonding=8 (warbound)
 (822454,208392,1,1,'',0,'','','',0),           -- ITEM_ACCOUNT_BANK_TAB_BAG, Tab 1
 (822455,208392,1,1,'',0,'','','',0);           -- ITEM_ACCOUNT_BANK_TAB_BAG, Tab 2
DELETE FROM character_inventory WHERE item IN (9000001,822454,822455);
INSERT INTO character_inventory (guid,bag,slot,item) VALUES
 (1,0,39,9000001),(1,0,100,822454),(1,0,101,822455);
```

Verbatim SQL — auth:

```sql
DELETE FROM account_bank_tab_settings WHERE battlenetAccountId=1;
INSERT INTO account_bank_tab_settings (battlenetAccountId,tabId,name,icon,description,depositFlags) VALUES
 (1,0,'Tab 1','','',1),                          -- DisableAutoSort ("Cleanup: Ignore this tab")
 (1,1,'Tab 2','','',0);
DELETE FROM account_bank_item WHERE battlenetAccountId=1;
```

`ITEM_ACCOUNT_BANK_TAB_BAG = 208392` (`ItemTemplate.h:838`). Note the
persisted `account_bank_item.bag` is the **tab index**, not `100+tab`:
`_SaveAccountBankItems` writes `stmt->setUInt8(1, tabIndex)`
(`Player.cpp:22330`), so `bag=0` is Tab 1 and `bag=1` is Tab 2 — the same
layout §4 above recorded. Slot 39 is the first free backpack slot
(`INVENTORY_SLOT_ITEM_START = 35`); slots 100/101 are
`ACCOUNT_BANK_SLOT_BAG_START + tabIndex`.

Client commands (all `./client.sh slice346-d3 …`, harness parked):

```
type '/target Thomas Westmill' ; key Return      # target the banker
click 454 358 right                              # right-click him -> Bank frame
click 164 554                                    # the "Warband Bank" tab
click 365 489                                    # "Deposit All Warbound Items"
```

### 8.2 B1 before the fix: Tab 1 flagged, Tab 2 clean -> Tab 2

`SELECT * FROM auth.account_bank_item;` after `saveall`:

```
battlenetAccountId  bag  slot  item     sourceRealm
1                   1    0     34       1        -- another warbound item of Chana's
1                   1    1     9000001  1        -- the candidate, in Tab 2 (bag = tab index 1)
```

`SELECT ci.bag,ci.slot,ci.item FROM character_inventory ci WHERE ci.guid=1 AND ci.slot>=39`
returns only the two tab bags — the candidate left the backpack. So the
*flagged* Tab 1 was correctly skipped and the generic fallback picked Tab 2:
`PickAutoDepositTab` returns 1. Screenshot `20261006-115744-bank-open.png`
(Bank frame, both tabs) and `20261006-115756-tab2-after-deposit.png`.

### 8.3 B2 before the fix — D3 observed: both tabs flagged, the scan deposits anyway

Chana kicked (`.kick` via the worldserver console, so the tab settings reload
at the next login), then, offline:

```sql
-- auth
DELETE FROM account_bank_item WHERE battlenetAccountId=1;
UPDATE account_bank_tab_settings SET depositFlags=1 WHERE battlenetAccountId=1;
-- characters
DELETE FROM character_inventory WHERE item=9000001;
INSERT INTO character_inventory (guid,bag,slot,item) VALUES (1,0,39,9000001);
```

Confirmed before the deposit: `account_bank_tab_settings` = `(1,0,…,1)` and
`(1,1,…,1)`; `character_inventory` has `0/39/9000001`. She re-entered the world,
the Warband Bank was opened and **Deposit All Warbound Items** clicked. After
`saveall`:

```
SELECT * FROM auth.account_bank_item;
battlenetAccountId  bag  slot  item     sourceRealm
1                   0    0     9000001  1        -- Tab 1: the tab the player told it to ignore

SELECT ci.bag,ci.slot,ci.item FROM character_inventory ci WHERE ci.guid=1 AND ci.slot>=39;
bag  slot  item
0    100   822454
0    101   822455                                 -- the candidate is gone from the backpack
```

`PickAutoDepositTab` returned `-1` (every tab flagged), and the unguarded
fallback scan stored the item in **Tab 1** anyway — exactly the D3 defect the
function's own comment promises not to do. Screenshot
`20261006-115916-d3-before.png`.

### 8.4 The fix (committed separately, `src/server/game/Handlers/BankHandler.cpp`)

The two settings vectors (`AccountBankTabSettings` / `CharacterBankTabSettings`)
have different `DynamicUpdateField` template arguments, so the check goes
through the same lambda-over-`auto const&` shape `PickAutoDepositTab` uses;
`PickAutoDepositTab` itself is untouched. `git diff` of the fix commit:

```diff
@@ -316,9 +316,24 @@ static bool TryAutoDepositItem(Player* player, BankType bank, Item* item)
     // First, try the tab whose DepositFlags match the item's category.
     if (int8 preferred = player->PickAutoDepositTab(bank, item); preferred >= 0)
         if (attemptStore(bagStart + uint8(preferred)))
             return true;

+    // A tab the player flagged "Cleanup: Ignore this tab" is not a destination, not even here:
+    // the fallback scan honours the same filter PickAutoDepositTab does.
+    auto tabDisabled = [&](uint8 tab) -> bool
+    {
+        auto disabled = [](auto const& tabs, uint8 index) -> bool
+        {
+            return index < tabs.size() &&
+                (static_cast<BagSlotFlags>(int32(*tabs[index].DepositFlags)) & BagSlotFlags::DisableAutoSort) != BagSlotFlags::None;
+        };
+
+        return (bank == BankType::Account)
+            ? disabled(player->m_activePlayerData->AccountBankTabSettings, tab)
+            : disabled(player->m_activePlayerData->CharacterBankTabSettings, tab);
+    };
+
     // Fall back to scanning all other tabs in order.
     for (uint8 i = 0; i < tabCount; ++i)
-        if (attemptStore(bagStart + i))
+        if (!tabDisabled(i) && attemptStore(bagStart + i))
             return true;
```

Decision (user, 2026-10-06, verbatim): **"Honour the filters in the fallback"**.

### 8.5 V — the `client.sh launch` fresh-prefix fix, as observed

First launch on this slice (`./client.sh slice346-d3 launch --no-harness`), with
the launcher fix that landed while this slice was created:

```
=== Waiting up to 150s for the character screen ===
  the launcher refused the prefix's Windows build - stamping /home/accoleon/wowmidnight/stacks/active/slice346-d3/client-prefix/pfx/system.reg
started
=== Waiting up to 150s for the character screen (after the build stamp) ===
  NOT logged in after 150s; the client's sockets:
  launcher said:
```

(exit 1, 4.4 s; a second identical run printed the same refusal.) The automatic
retry did **not** recover the prefix, and the cause is mechanical: the kill step
is `cx "wineserver -k"`, but `wineserver` is **not on the client container's
`PATH`** (`PATH=/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin`,
`command -v wineserver` -> not found; the binary is
`/usr/share/steam/compatibilitytools.d/proton-cachyos-slr/files/bin/wineserver`),
so the failure is swallowed by `>/dev/null 2>&1 || true`. The still-live
wineserver keeps build 22000 in memory (the retry's launcher reads it and
refuses again) and writes 22000 back over the stamp when it exits
(`system.reg` mtime 11:55:23, keys back to `22000`/`Microsoft Windows 10`).
The retry also does not clear `client-state/launcher.log`, so
`wait_login`'s `launcher_refused` sees attempt 1's refusal on its first poll and
bails in ~1 s (that is why each run cost 4.4 s instead of 150 s).

Drop-in proof that the stamp itself is right: with **no wineserver alive**, the
same stamp + `./client.sh slice346-d3 launch --no-harness` reached the character
screen on its own —

```
=== Waiting up to 150s for the character screen ===
  logged in - the client holds a world socket (:8185), i.e. it is at the character list
  sockets: 1119 8181 8185
```

— 21.9 s, exit 0. Both fixes (absolute `wineserver` path + a cleared
`launcher.log`) were reported to the main session, which landed them in
`client.sh`; this slice did not re-verify that revision end to end.

### 8.6 B2 after the fix: both tabs still flagged -> nothing moves

With Chana offline the item was put back in the backpack and the account-bank
rows cleared; both tabs stayed `depositFlags = 1`. Confirmed **before** the
deposit:

```
SELECT name,online FROM characters WHERE guid=1;            -> Chana 0
SELECT ci.bag,ci.slot,ci.item FROM character_inventory ci WHERE ci.guid=1 AND ci.slot>=39;
  0 39 9000001 / 0 100 822454 / 0 101 822455
SELECT * FROM auth.account_bank_item;                       -> (empty)
SELECT * FROM auth.account_bank_tab_settings;
  1 0 Tab 1  1
  1 1 Tab 2  1
```

She re-entered the world, the Warband Bank was opened and **Deposit All
Warbound Items** clicked (`enter-world`, then `click 454 358 right`,
`click 164 554`, `click 365 489`). After `saveall`:

```
SELECT * FROM auth.account_bank_item;                       -> (empty)
SELECT ci.bag,ci.slot,ci.item ... WHERE ci.guid=1 AND ci.slot>=39;
  0 39 9000001      -- the candidate, still in the backpack
  0 100 822454      -- tab bags, stable
  0 101 822455
SELECT guid,itemEntry,owner_guid,count,flags FROM item_instance WHERE guid=9000001;
guid     itemEntry  owner_guid  count  flags
9000001  197795     1           5      1
```

Nothing moved: the D3 defect is gone. Screenshot
`20261006-120356-d3-after.png` (and a 1000x563 `…-d3-after-small.jpg`): Warband
Bank Tab 1 open and empty, the stack still in the backpack.

### 8.7 Build / boot after the fix

* `./dev-loop.sh --stack slice346-d3` (incremental): `build: 2s` (one object
  file, `Handlers/BankHandler.cpp.o`), worldserver deployed + `ready again
  after 11s`, bnetserver `0s`; banner `TrinityCore rev. 739974e54279 … (slice/slice346-d3 branch)`.
* `op=logs grep="Missing name|DBGRAUTO|EQUIP_ERR" match=count` over the whole
  `Server.log` -> `0  0  0` (no config-key flood, no probe, no equip-error
  flood).
* The `sql/updates/world/master/` id-reuse warning (`2026_10_03_01 2026_10_03_02`)
  is the template's; this slice changes no SQL.

### 8.8 Not proven / left as-is

* **B1 after the fix was not re-run**: the Tab 1-flagged/Tab 2-clean arm was
  taken before the fix (`bag = 1`), and the fallback change can only remove
  destinations, never add one, so Tab 2 remains the only unflagged tab — but
  that is an argument, not an observation, and the arm was not re-measured.
* The priority-category arm (C) was not attempted (budget).
* `HandleSortAccountBankBags` is still the `ItemHandler.cpp` TODO stub.
* No config key, no migration, phases 4/5 untouched; `grep -r DBGRAUTO tree/src/`
  is empty (this slice's tree never carried a probe).

## 9. V re-verified, the D3 guard, and the category arm (slice346-deposit2)

Slice `slice346-deposit2` (branch `slice/slice346-deposit2`, from `bots`
`cd50bdf9b5`). **No source change** — verification only. Client commands are
`./client.sh slice346-deposit2 …`; the harness overlay was ON (the brief's
plain `launch`, no `--no-harness`), so its 1180x300 top-left box is in the
captures (the bank frame and buttons are below it). Character **Chana**
(guid 1, account 1, battlenetAccountId 1), banker **Thomas Westmill**
(entry 43822).

### 9.1 V — the launcher repair, end to end

**First launch on the slice's untouched fresh prefix** (template build `19045`,
mtime 2026-09-27; `/etc/machine-id` created first, as the brief required — no
manual stamp, no manual `wineserver -k`), `./client.sh slice346-deposit2 launch`:

```
=== Launching the game client -> 127.0.0.1 ===
started

=== Waiting up to 300s for the character screen ===
  the launcher refused the prefix's Windows build - stamping /home/accoleon/wowmidnight/stacks/active/slice346-deposit2/client-prefix/pfx/system.reg
  the prefix's wineserver would not stop - the stamp may not stick
started

=== Waiting up to 300s for the character screen (after the build stamp) ===
  NOT logged in after 300s; the client's sockets: 
  launcher said:
  full launcher log: …/client-state/launcher.log   (screenshot: ./client.sh … shot)
```
exit 1, 4.3 s. The stamp line printed, but the retry did not recover. Root
cause, measured directly: the kill ran as **root** and the prefix is owned by
uid 1000 —
```
$ WINEPREFIX=/prefix/pfx … /usr/share/steam/compatibilitytools.d/proton-cachyos-slr/files/bin/wineserver -k
wineserver: /prefix/pfx is not owned by you
kill rc=1
```
— swallowed by `>/dev/null 2>&1 || true`, so the live wineserver kept build
`22000` in memory through the retry (the relaunched launcher refused again) and
then wrote `22000` back over the correct stamp on exit (`CurrentBuild` read
`22000` right after). The absolute-path fix alone was necessary but not
sufficient; reported to the main session, which landed the uid fix in
`client.sh` (root repo, commit `8496a98`): the kill and its `-w` wait now run
through `setpriv --reuid=${CLIENT_UID:-1000} --regid=${CLIENT_GID:-1000}
--clear-groups` and their output is no longer discarded.

**Fabricated-trap re-verify of the fixed `client.sh`** (per the main session):

1. with no wineserver alive for the prefix, the four keys were set back to the
   trap's values (`CurrentBuild`/`CurrentBuildNumber` = `22000` in both the
   `[Software\\Microsoft\\Windows NT\\CurrentVersion]` and the `Wow6432Node`
   stanza; `DisplayVersion` = `21H1`);
2. asserted: `22000` x2, `21H1` x2, `(no wine procs)`;
3. `./client.sh slice346-deposit2 launch --wait 200`, verbatim:

```
=== Launching the game client -> 127.0.0.1 ===
started

=== Waiting up to 200s for the character screen ===
  the launcher refused the prefix's Windows build - stamping /home/accoleon/wowmidnight/stacks/active/slice346-deposit2/client-prefix/pfx/system.reg
started

=== Waiting up to 200s for the character screen (after the build stamp) ===
  logged in - the client holds a world socket (:8185), i.e. it is at the character list
  sockets: 1119 8181 8185 
  next: ./client.sh slice346-deposit2 enter-world   (or shot / addon dump)
```
exit 0, **23 s**. The retry's launcher read the stamped build
(`launcher.log`: `Operating System: Wine/Microsoft Windows 10.0.26100`, then
`Starting WoW client...`), and the kill printed **nothing** (no "would not
stop"); the registry read `26100` x2 *after* the kill — the write-back bug is
gone.

One environment note worth keeping: killing the wineserver of an in-flight
client can leave the **container's compositor stale** — two later launches died
right after `D3d12 Device Create Successful` (gx.log stops there, no window,
no world socket, exit 1 after the full wait). `./client.sh slice346-deposit2
restart` (the prefix and `/etc/machine-id` both survive a container restart)
cleared it, and the next launch reached the character list in **21 s**.

### 9.2 B1_after — the D3 regression guard

Chana offline; fixture (verbatim):

```sql
-- characters
UPDATE characters SET map=0,position_x=-8904.07,position_y=617.5,position_z=99.6162,zone=1519,orientation=0 WHERE guid=1;
INSERT INTO item_instance (guid,itemEntry,owner_guid,count,charges,flags,enchantments,text,bonusListIDs,context) VALUES
 (9000001,197795,1,5,'',1,'','','',0),(822454,208392,1,1,'',0,'','','',0),(822455,208392,1,1,'',0,'','','',0);
INSERT INTO character_inventory (guid,bag,slot,item) VALUES (1,0,39,9000001),(1,0,100,822454),(1,0,101,822455);
-- auth
INSERT INTO account_bank_tab_settings (battlenetAccountId,tabId,name,icon,description,depositFlags) VALUES
 (1,0,'Tab 1','','',1),(1,1,'Tab 2','','',0);   -- Tab 1 = DisableAutoSort
DELETE FROM account_bank_item WHERE battlenetAccountId=1;
```

Commands: `enter-world`; `click 454 358 right` (Thomas Westmill →
Bank frame); `click 164 554` (Warband Bank tab); `click 365 489` (**Deposit All
Warbound Items**); `saveall`. Screenshot
`20261006-121846-section9-B1-after-deposit.png`.

After `saveall`:
```
SELECT * FROM auth.account_bank_item;
battlenetAccountId  bag  slot  item     sourceRealm
1                   1    0     34       1        -- another warbound item of Chana's
1                   1    1     9000001  1        -- the candidate, in Tab 2 (bag = tab index 1)
SELECT ci.bag,ci.slot,ci.item FROM character_inventory ci WHERE ci.guid=1 AND ci.slot>=39;
0    100   822454
0    101   822455                                 -- candidate left the backpack
```
**PASS**: the flagged Tab 1 was skipped, the warbound item landed in Tab 2
(`bag = 1`).

### 9.3 C1 — the priority-category arm with an unbound BoE reagent

Chana kicked (`.kick Chana`) so the tab settings reload at the next login; then
offline:
```sql
-- auth
UPDATE account_bank_tab_settings SET depositFlags=128 WHERE battlenetAccountId=1 AND tabId=0;  -- Tab 1 = PriorityReagents
UPDATE account_bank_tab_settings SET depositFlags=0   WHERE battlenetAccountId=1 AND tabId=1;
DELETE FROM account_bank_item WHERE battlenetAccountId=1;
-- characters
INSERT INTO item_instance (guid,itemEntry,owner_guid,count,charges,flags,enchantments,text,bonusListIDs,context) VALUES
 (9000001,197795,1,5,'',1,'','','',0),(9000011,2589,1,3,'',0,'','','',0);  -- 2589 Linen Cloth, flags=0 (unbound)
INSERT INTO character_inventory (guid,bag,slot,item) VALUES (1,0,38,9000001),(1,0,39,9000011);
```
(No warbound crafting reagent exists in this build: `ItemSparse` has exactly
one `Bonding=8` row, 197795, whose `Flags2 = 0x6000`, so an **unbound** BoE
reagent drives the arm — `CanAccountBankItem`/`GetItemsForBankAutoDeposit`
accept it.)

Same three clicks. After `saveall`:
```
SELECT abi.battlenetAccountId,abi.bag,abi.slot,abi.item,ii.itemEntry,ii.flags
  FROM account_bank_item abi LEFT JOIN characters.item_instance ii ON ii.guid=abi.item
  WHERE abi.battlenetAccountId=1 ORDER BY abi.bag,abi.slot;
battlenetAccountId  bag  slot  item     itemEntry  flags
1                   0    0     9000011  2589       0        -- reagent -> Tab 1 (PriorityReagents)
1                   1    0     9000001  197795     1        -- non-reagent -> Tab 2 (generic fallback)
SELECT ci.bag,ci.slot,ci.item … WHERE ci.guid=1 AND ci.slot>=38;
0    100   822454
0    101   822455                                 -- both candidates left the backpack
```
**PASS**: the split follows the category — the reagent took the
`PriorityReagents` tab (`bag = 0`) and the non-reagent candidate took the
generic tab (`bag = 1`). Screenshots
`20261006-123111-section9-C1-warband-tab.png`,
`20261006-123124-section9-C1-after-deposit.png`.

### 9.4 Build / boot

`op=logs grep="Missing name|DBErrors|ERROR|Exception" match=count` over the
whole `Server.log` -> `0 0 0 0`. No build was run in this slice.

### 9.5 What was and was not proven

* **Proven.** V: the fixed `client.sh` detects the refusal, kills the prefix's
  wineserver **as its owner** (silently, no "would not stop"), stamps, and the
  retry reaches the character list (23 s), the stamp surviving the kill
  (`26100` after). B1_after: the flagged Tab 1 is skipped and the warbound item
  lands in Tab 2 (`bag = 1`). C1: a `PriorityReagents` Tab 1 takes the unbound
  reagent (`bag = 0`) while the non-reagent candidate falls through to Tab 2
  (`bag = 1`).
* **NOT proven — the banner mismatch.** The slice's worldserver ran the shared
  artifact banner `TrinityCore rev. df0caa40f3e4 … (bots branch)`, which is an
  **ancestor of `bots` tip `cd50bdf9b5`** and therefore **predates the D3
  fallback fix `50a78590b4`** (no `./dev-loop.sh --stack` was run in this
  slice). Neither arm above executes the fallback's changed code: B1_after
  resolves through `PickAutoDepositTab`'s *preferred* tab (Tab 2), and C1's
  tabs carry no `DisableAutoSort` bit. So B1_after is **not** a regression
  guard for the D3 fix on this binary, and a build at `cd50bdf9` + a re-run is
  required to make it one. (Compare §8.2, where the same B1 result was recorded
  *before* the fix.)
* **NOT run — C2.** Budget; needs a second relog.
* `HandleSortAccountBankBags` is still the `ItemHandler.cpp` TODO stub; no
  config key, no migration, phases 4/5 untouched.
