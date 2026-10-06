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

## 8. Retry: the positive reagent deposit, with the chord fixed (2026-10-06, session 7)

Slice `slice346-deposit` (branch `slice/slice346-deposit`, based on `bots` `df0caa40f3e4` — the
currently integrated 346 tip, and the live image revision). Goal: close §7's open cell — an
*actual* reagent deposit into a tab flagged `PriorityReagents`. No source change was made or is
committed; the deliverable is this evidence.

### 8.1 The two prefix traps hit on the way to the client

Both are already known (`trap client-prefix-win-build`, §6 above) and both cost time again on a
fresh slice:

* first `launch` (cold prefix) → the launcher exited with
  `Unsupported (End of Service) Windows version: Microsoft Windows 11, 22000` and
  `Failed to open /etc/machine-id, error No such file or directory.`; the repo's `client.sh` does
  not stamp either. Fixed **in the slice's own prefix** (never a repo file): the four version values
  (`CurrentBuild`/`CurrentBuildNumber` = `26100`, `ProductName` = `Microsoft Windows 11`,
  `DisplayVersion` = `24H2`) on both
  `HKLM\Software\Microsoft\Windows NT\CurrentVersion` and `…\Wow6432Node\…` in
  `client-prefix/pfx/system.reg`, plus `printf … > /etc/machine-id` inside the client container,
  then relaunch. Nothing else about the client changed.
* `client.sh launch` on the repaired prefix reached the character list in 20 s.

### 8.2 Seed SQL (characters DB, Chana guid 1 offline; verbatim)

```sql
-- unlock the reagent bank + park next to Kirsten Westmill (creature entry 43819, map 0, zone 1519)
UPDATE characters SET playerFlagsEx = playerFlagsEx | 1, bankTabs = 1, bankSlots = 0, online = 0,
  map = 0, zone = 1519, position_x = -8894.4, position_y = 622.2, position_z = 99.589,
  orientation = 0.0 WHERE guid = 1;

-- the tab bag (ITEM_CHARACTER_BANK_TAB_BAG 242709) at bank bag slot 63, mirroring HandleBuyBankTab
INSERT INTO item_instance (guid,itemEntry,owner_guid,creatorGuid,giftCreatorGuid,count,duration,
  charges,flags,enchantments,randomBonusListId,durability,playedTime,createTime,text,
  battlePetSpeciesId,battlePetBreedData,battlePetLevel,battlePetDisplayId,context,bonusListIDs) VALUES
 (9000020,242709,1,0,0,1,0,NULL,0,'0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ',0,0,0,0,NULL,0,0,0,0,0,NULL);

-- the two crafting reagents (ItemSparse.Flags2 = -2147475456 = 0x80002000, so IsCraftingReagent())
INSERT INTO item_instance (guid,itemEntry,owner_guid,creatorGuid,giftCreatorGuid,count,duration,
  charges,flags,enchantments,randomBonusListId,durability,playedTime,createTime,text,
  battlePetSpeciesId,battlePetBreedData,battlePetLevel,battlePetDisplayId,context,bonusListIDs) VALUES
 (9000011,2589,1,0,0,3,0,NULL,0,'0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ',0,0,0,0,NULL,0,0,0,0,0,NULL),
 (9000012,2592,1,0,0,2,0,NULL,0,'0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ',0,0,0,0,NULL,0,0,0,0,0,NULL);

INSERT INTO character_inventory (guid,bag,slot,item) VALUES
 (1,0,39,9000011),(1,0,40,9000012),(1,0,63,9000020);

REPLACE INTO character_bank_tab_settings (characterGuid,tabId,name,icon,description,depositFlags)
  VALUES (1,0,'Tab 1','','',128);   -- 128 = BagSlotFlags::PriorityReagents (0x0080)
```

Read-back before the login (the "before" state):

```
bag  slot  item     itemEntry  count
0    35    34       41751      10
0    36    28       34657      1
0    37    37       142320     1
0    38    38       142320     1
0    39    9000011  2589       3
0    40    9000012  2592       2
0    63    9000020  242709     1

characterGuid  tabId  name   ...  depositFlags
1              0      Tab 1       128

guid     itemEntry  owner_guid  count
9000011  2589       1           3
9000012  2592       1           2
9000020  242709     1           1
```

### 8.3 Build / boot

* `./dev-loop.sh --stack slice346-deposit` → `build: 7s` (then `3s` on the reverted tree),
  worldserver "ready again after 10s".
* `op=logs grep="Missing name|DBErrors" match=count` → `0` / `0`.
* Binary banner: `TrinityCore rev. df0caa40f3e4 … (slice/slice346-deposit branch)`.

### 8.4 The client path that worked (verbatim)

`INTERACTTARGET` was bound in the slice's own
`client/_retail_/WTF/Account/1#1/bindings-cache.wtf` (**before** the launch, so no `/reload` was
needed) — the account the client logs in as is auth account id 1, username `1#1`:

```
bind SHIFT-I INTERACTTARGET
```

```bash
./client.sh slice346-deposit launch --no-harness --wait 120
./client.sh slice346-deposit enter-world
./client.sh slice346-deposit type '/target Kirsten Westmill'
./client.sh slice346-deposit key shift+i          # the chord: ONE keyinject spec k:42+k:23
./client.sh slice346-deposit shot --name A-before-deposit
./client.sh slice346-deposit click 360 490        # "Deposit All Reagents", measured centre
./client.sh slice346-deposit shot --name A-after-deposit
```

`key shift+i` (the trap's whole point — `SHIFT-I` is a bare `i`) opened the Bank frame on the first
try; the frame is screenshot-verified (`20261006-112347-A-bank-open-with-chord.png`, title "Bank",
tab "Tab 1", the red **Deposit All Reagents** button). Click delivery was independently verified in
this session by switching the frame's Warband Bank tab with `click 170 550` and back with
`click 85 550`.

### 8.5 The handler's own decision (temporary ERROR probe, reverted)

A `TC_LOG_ERROR("server.loading", "DBGRAUTO …")` probe around the upstream body (build with the probe
in, then clicked once, then **reverted** — the committed tree is probe-free, `git diff --stat`
empty). Verbatim Server.log lines for the single clicking round:

```
DBGRAUTO inbox banker=Creature-0-1-0-0-43819-0000000383 tabCount=1 bankBagSlots=0
DBGRAUTO bag63 entry=242709 containerSlots=98 isBag=1
DBGRAUTO reagents=2 invSlots=16
DBGRAUTO tpl2589 flags0=0 flags1=-2147475456 flags2=0 flags3=16384 isReagent=1 class=7 quality=1
DBGRAUTO tpl2592 flags0=0 flags1=-2147475456 flags2=0 flags3=16384 isReagent=1 class=7 quality=1
DBGRAUTO item entry=2589 count=3 bag=255 slot=39 msg=0 destSize=1
DBGRAUTO item entry=2592 count=2 bag=255 slot=40 msg=0 destSize=1
```

* the packet **arrives**, `CanUseBank` passes, `NumCharacterBankTabs = 1`, and the slot-63 item is
  entry 242709 with 98 container slots (`isBag=1`);
* `GetCraftingReagentItemsToDeposit()` returns **both** reagents (templates `isReagent=1`);
* `CanBankItem(NULL_BAG, NULL_SLOT, dest, item, false, true, true)` returns **`msg = 0`
  (`EQUIP_ERR_OK`)** with `destSize = 1` for each — i.e. the `PriorityReagents` filter on the
  loaded `character_bank_tab_settings` row accepts them. This is §7.3's code-derived expectation,
  now observed.

Note on reading the probe: after a successful deposit the reagents live in the **bank**, and
`GetCraftingReagentItemsToDeposit()` scans `ItemSearchLocation::Inventory` only, so a *second*
click in the same session logs `reagents=0` with no item lines — that is the post-success state, not
a refusal.

### 8.6 SQL after `/saveall` (the "after" state)

```
bag      slot  item     itemEntry  count
0        35    34       41751      10
0        36    28       34657      1
0        37    37       142320     1
0        38    38       142320     1
9000020  0     9000011  2589       3     <-- Linen Cloth x3, inside the tab bag
9000020  1     9000012  2592       2     <-- Wool Cloth  x2, inside the tab bag
0        63    9000020  242709     1     <-- the tab bag itself: UNCHANGED position

copies_2589 = 1
copies_2592 = 1
orphans     = 0        -- no item_instance row of guid 1 without a character_inventory row
```

Slots 39/40 are empty for Chana; the tab-bag guid is unchanged (9000020, still at bag 0 slot 63);
the `item_instance` rows survive with the right counts; exactly one copy of each item exists (no D1
echo); no orphan `item_instance` row (no D2 echo). **PASS.**

### 8.7 Screenshots (client-area-exact 1280x720, undecorated at 0,0)

| file | what it shows |
| --- | --- |
| `20261006-112347-A-bank-open-with-chord.png` | Bank frame opened by `key shift+i`; tab "Tab 1"; red **Deposit All Reagents** button; both reagents in the backpack |
| `20261006-112347-A-before-deposit.png` | the same frame immediately before the click |
| `20261006-112349-A-after-deposit.png` | immediately after `click 360 490` |
| `crop-A-before-backpack.jpg` / `crop-A-after-backpack.jpg` | the backpack region before/after (the two reagents leave it) |

### 8.8 Honestly: what was and was not proven

* **Proven (new)**: with one character bank tab whose `depositFlags = 128`
  (`PriorityReagents`), the client's red **Deposit All Reagents** button sends
  `CMSG_AUTO_DEPOSIT_CHARACTER_BANK`, and the upstream handler deposits **both** crafting reagents
  into the tab bag at bag 63 (slots 0 and 1), `msg = 0` for each — closing §7's open cell. The
  chord form `key shift+i` is what makes the frame openable headlessly.
* **Not proven / left open**: the same proof for a tab whose `depositFlags` combines
  `PriorityReagents` with other priority bits (only `128` was exercised); a UI-driven
  `CMSG_UPDATE_BANK_TAB_SETTINGS` round-trip (the flag was seeded); and the *negative* case with a
  general `depositFlags = 0` tab was not re-tested here (§4 covers it).
