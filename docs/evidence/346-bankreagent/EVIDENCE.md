# Item 346 — character bank auto-deposit (reagent bank) restored to upstream: evidence

Slice `slice346-bankreagent` (branch `slice/slice346-bankreagent`, based on `bots`
`787b33f68171`, i.e. all five 346 phases integrated). The change reverts the
phase-3b rewrite of `WorldSession::HandleAutoDepositCharacterBank`
(`src/server/game/Handlers/BankHandler.cpp`) to the upstream body; nothing else
in the file (or the tree) was touched.

## 1. The change

`HandleAutoDepositCharacterBank` below its existing `CanUseBank(...)` guard
(`TC_LOG_DEBUG("network", "WORLD: HandleAutoDepositCharacterBank - {} not found …")`)
now deposits crafting reagents through
`CanBankItem(NULL_BAG, NULL_SLOT, dest, item, false, true, true)` — the 7th
argument is `reagentBankOnly` — exactly as `origin/master` and as `bots` before
3b (`c9d064379b56`). The 3b body's `if (GetCharacterBankTabCount() == 0)
{ SendEquipError(EQUIP_ERR_BANK_FULL); return; }` and its
`TryAutoDepositItem(BankType::Character)` routing are gone.

`TryAutoDepositItem`, `GetItemsForBankAutoDeposit`, `PickAutoDepositTab` and
`GetItemAutoDepositCategory` are **untouched**: they remain for the account
(`HandleAutoDepositAccountBank`) path. The `BankType::Character` arms of
`TryAutoDepositItem` are now unused — intentional fork parity, not "cleanup".

`git diff --stat` on the committed tree: `1 file changed, 16 insertions(+), 9 deletions(-)`.

## 2. Build / boot

* `./dev-loop.sh --stack slice346-bankreagent` → `build: 3s`, worldserver and
  bnetserver deployed, worldserver "ready again after 15s", green.
* `op=logs grep="Missing name" match=count` → `0`.
* No new `DBErrors.log` lines: `grep -c "2026-10-06" logs/worldserver/DBErrors.log`
  → `0` (the file's 3502 lines are the pre-existing template noise).
* The temporary `DBGRAUTO` ERROR probe used in §4 was reverted before the
  commit; `grep -r DBGRAUTO tree/src/` is empty.

## 3. Fixture (slice's own DB, Chana guid 1, account 1 / bnet 1)

Verbatim SQL (characters DB):

```sql
-- unlock the reagent bank + park next to Kirsten Westmill <Banker> (guid 314006,
-- map 0, -8893.56, 624.264, 99.589), trade district Stormwind
UPDATE characters SET playerFlagsEx = playerFlagsEx | 1, bankTabs=0, bankSlots=0,
  map=0, zone=1519, position_x=-8894.4, position_y=622.2, position_z=99.589
  WHERE guid=1;
```

The unlock lives in `characters.playerFlagsEx` (`PLAYER_FLAGS_EX_REAGENT_BANK_UNLOCKED
= 0x1`, `Player.h:556`); the tab count is `characters.bankTabs` →
`Player::SetCharacterBankTabCount` (`Player.cpp:18525`) →
`GetCharacterBankTabCount()` = `ActivePlayerData::NumCharacterBankTabs`
(`Player.h:1504`).

Two crafting reagents (both `ItemSparse.Flags2 = -2147475456` = `0x80002000`,
i.e. `ITEM_FLAG2_USED_IN_A_TRADESKILL = 0x80000000`, so
`ItemTemplate::IsCraftingReagent()` is true) inserted while Chana is offline,
in backpack slots 39/40:

```sql
INSERT INTO item_instance (guid,itemEntry,owner_guid,count,enchantments,context) VALUES
 (9000011,2589,1,3,'0 0 …0',0),   -- Linen Cloth x3
 (9000012,2592,1,2,'0 0 …0',0);   -- Wool Cloth  x2
INSERT INTO character_inventory (guid,bag,slot,item) VALUES
 (1,0,39,9000011),(1,0,40,9000012);
```

## 4. What the client actually does — and why the "0 purchased tabs" premise does not hold

Client: `./client.sh slice346-bankreagent launch --no-harness`, entered world as
**Chana**, bank frame opened with `/target Kirsten Westmill` + `SHIFT-I`
(`INTERACTTARGET`; the account's `bindings-cache.wtf` had no such bind — it was
added and `/reload`ed).

**With `bankTabs = 0` and the reagent bank unlocked** the Bank frame shows only
the purchase prompt and **no deposit button at all**
(`20261006-100426-bank8.png`: title "Bank", "The Bank offers additional storage
for your items. Do you wish to purchase this tab?", tabs `Bank` / `Warband
Bank`). There is no "Deposit All Reagents" control, so the client sends no
`CMSG_AUTO_DEPOSIT_CHARACTER_BANK` — this contradicts the task's premise that
the button is clickable with 0 tabs.

**With one character bank tab** (seeded as `bankTabs=1` plus a
`ITEM_CHARACTER_BANK_TAB_BAG` entry 242709 at bag 0 slot 63, mirroring
`HandleBuyBankTab`) the Bank frame renders the grid and the red **"Deposit All
Reagents"** button (`20261006-100607-banktab.png`). Clicking it
(`20261006-100628-after-deposit.png`) left both reagents where they were:

```sql
SELECT guid,bag,slot,item FROM character_inventory WHERE guid=1 AND slot>=39;
1   0   39   9000011
1   0   40   9000012
1   0   63   9000020     -- the tab bag
```

A temporary ERROR probe in the handler (reverted) showed the packet does arrive
and the server refuses it:

```
DBGRAUTO inbox banker=Creature-0-1-0-0-43819-0000000001 tabCount=1 unlocked=true settingsSize=1 flags0=0
DBGRAUTO item entry=2589 count=3 msg=96 destSize=0
DBGRAUTO item entry=2592 count=2 msg=96 destSize=0
```

`msg = 96 = EQUIP_ERR_REAGENT_BANK_FULL`; nothing deposited.

**Why.** In this core (post-11.2; commit `5cf0c6c8bb "Core: Updated to 11.2.0"`)
the separate reagent-bank slot range was removed and `CanBankItem(...,
reagentBankOnly=true)` stores only into *character bank tab bags* 63..68 whose
`CharacterBankTabSettings[i].DepositFlags` contains `BagSlotFlags::PriorityReagents`
(`Player.cpp:11233-11260`). With 0 tabs there is no bag and no settings entry,
so `reagentBankOnly` finds no destination and returns
`EQUIP_ERR_REAGENT_BANK_FULL` — i.e. the upstream body **also** cannot deposit
with 0 purchased tabs. The unlock flag is not consulted anywhere in the current
`CanBankItem` (the pre-11.2 `IsReagentBankUnlocked()` check was deleted in that
very commit). The task's "needs only PLAYER_FLAGS_EX_REAGENT_BANK_UNLOCKED — no
purchased bank tabs" describes the pre-11.2 model and is stale for this tree.

## 5. Honestly: what was and was not proven

* **Proven**: the 3b early return and the `TryAutoDepositItem(BankType::Character)`
  routing are gone; the handler is upstream's body; build and boot are green
  (`Missing name` = 0, no new `DBErrors.log` lines); with one *general* tab
  (`DepositFlags = 0`) the fixed handler refuses with
  `EQUIP_ERR_REAGENT_BANK_FULL` and deposits nothing — the new
  `PriorityReagents`-only filter is live, so reagents can no longer be pushed
  into a general bank tab (which is exactly what 3b's `TryAutoDepositItem`
  fallback did).
* **NOT proven / contradicted by this client**: "with 0 purchased tabs the
  deposit button deposits reagents into the reagent bank's bag slot". There is
  no deposit button in that state, and upstream's `reagentBankOnly` path has no
  destination without a tab flagged `PriorityReagents`. Reproducing an actual
  deposit needs a tab whose `DepositFlags` includes `PriorityReagents` (set
  through the tab-settings UI), which was out of the remaining budget.
  A second attempt with the flag actually set (`depositFlags = 128`, §7) still
  did not deposit — see §7 for what was and was not established.
* No A/B build was spent on the pre-fix no-op: the removed early return makes
  that no-op predictable from the code, and the client-side finding above is
  the more important one.

## 6. Environment traps hit (client prefix)

* `launch` died with `Unsupported (End of Service) Windows version: Microsoft
  Windows 11, 22000` (wine stamps win11 on the first start of the reflinked
  prefix). Cleared by setting `CurrentBuild`/`CurrentBuildNumber` = 26100 plus
  `ProductName` = "Microsoft Windows 11", `DisplayVersion` = "24H2" on both
  `HKLM\Software\Microsoft\Windows NT\CurrentVersion` and `…\Wow6432Node\…` in
  `client-prefix/pfx/system.reg`, `wineserver -k`, relaunch (as
  `trap client-prefix-win-build` says).
* The container had no `/etc/machine-id`; created one.
* Client account `1#1`'s `bindings-cache.wtf` carries no `INTERACTTARGET`
  binding; `bind SHIFT-I INTERACTTARGET` was added and `/reload`ed.

## 7. Second attempt: the tab really flagged `PriorityReagents` (2026-10-06, later)

### 7.1 Where the flag persists

`grep` of the prepared statements: `CharacterDatabase.cpp:849-851` —
`SELECT tabId, name, icon, description, depositFlags FROM character_bank_tab_settings
WHERE characterGuid = ?` / `INSERT INTO character_bank_tab_settings (characterGuid,
tabId, name, icon, description, depositFlags) VALUES (?,?,?,?,?,?)` /
`DELETE FROM character_bank_tab_settings WHERE characterGuid = ?`. So the tab's
deposit flags live in `characters.character_bank_tab_settings.depositFlags`.
`BagSlotFlags::PriorityReagents = 0x0080` (`Player.h:865`).

SQL used (character offline):

```sql
REPLACE INTO character_bank_tab_settings (characterGuid,tabId,name,icon,description,depositFlags)
  VALUES (1,0,'Tab 1','','',128);
-- row confirmed: 1  0  Tab 1     128
```

The character then logged in fresh (settings load at login via
`CHAR_SEL_CHARACTER_BANK_TAB_SETTINGS`), the Bank frame was opened, and the
`Deposit All Reagents` button clicked twice (full-res `(400,527)` then the
coordinate `(372,520)` that had demonstrably produced a packet earlier).

### 7.2 Result

Nothing deposited, and — this is the important part — the temporary `DBGRAUTO`
probe (rebuilt in, `force=true`) logged **no line at all**, i.e. no
`CMSG_AUTO_DEPOSIT_CHARACTER_BANK` reached the handler for those two clicks:

```
op=logs grep=DBGRAUTO match=tail  ->  (no output; exit 0)
```

Why the click did not land: after the worldserver restart the world client
would not re-open the Bank frame headlessly. `SHIFT-I` cannot be delivered as a
chord (the injector presses/releases `shift` and `i` separately, so the client
sees plain `i`), and the fallback `SetBinding("B","INTERACTTARGET")` binding
that had opened the frame once (`20261006-101705-bank4.png`, 944 KB — frame
open, `Tab 1`, red *Deposit All Reagents*) no longer fired afterwards
(`20261006-101911-bankframe2.png`, `20261006-101921-bankframe3.png` — the
cropped pixels show the world, not the Bank window). The budget ran out before
the interact path could be re-established.

### 7.3 What §7 establishes

* **Server side (read, not run)**: the *only* gate on the `reagentBankOnly`
  destination is `CharacterBankTabSettings[i - BANK_SLOT_BAG_START].DepositFlags
  & BagSlotFlags::PriorityReagents` (`Player.cpp:11236` and `:11252`); there is
  no `IsReagentBankUnlocked()` check anywhere in `CanBankItem` (`Player.cpp:11117-11263`).
  Our settings row carries `128` and the load path reads exactly that column, so
  a delivered packet should have deposited into bag 63 slot 0 (plus stacks).
  **Not observed** (no packet arrived), so this stays a code-derived statement.
* **Still not proven**: an actual reagent deposit. The failure is client-side
  delivery in this headless harness, not a server refusal — so §7 neither
  confirms nor refutes the positive case.
* **Question 4 — does a UI purchase default `DepositFlags` to
  `PriorityReagents`?** No: the purchase handler writes it explicitly as
  `BagSlotFlags::None` — `BankHandler.cpp:240`,
  `_player->SetCharacterBankTabSettings(slot, ChatHandler(this).PGetParseString(
  LANG_BANK_TAB_NAME, slot + 1), "", "", BagSlotFlags::None)`. So the seeded
  `depositFlags = 0` was faithful to a purchased tab, not a seed artifact. The
  client can change it afterwards through `CMSG_UPDATE_BANK_TAB_SETTINGS`
  (`Player.cpp:20749`), which is the only way a `PriorityReagents` tab arises in
  practice. A UI *purchase* was not performed (`bankTabs` is already 1, so the
  next purchase would have added tab 2).
