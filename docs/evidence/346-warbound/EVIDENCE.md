# Item 346 phase 5 — warbound-binding acceptance (slice `slice346-warbound`)

Branch `slice/slice346-warbound`, worktree `stacks/active/slice346-warbound/tree`, base `bots` `787b33f68171`.
No source change (acceptance slice): a single evidence commit; the tree is probe-free (`grep -r WARBANDPROBE` = 0).

## The exact mail-gate predicate (read from this tree)

`src/server/game/Handlers/MailHandler.cpp` (the fork's phase-5 arms), per attachment, in order:

1. `if (!item->CanBeTraded(true))` → `MAIL_ERR_EQUIP_ERROR / EQUIP_ERR_MAIL_BOUND_ITEM` (73, *"You can't mail
   soulbound items."*). `Item::CanBeTraded(mail=true, trade=false)` (`Item.cpp:1342-1348`) is
   `(!mail || !IsBoundAccountWide()) && (IsSoulBound() && (!IsBOPTradeable() || !trade))` — with `mail=true`
   this refuses any **soulbound item whose ItemTemplate lacks `ITEM_FLAG_IS_BOUND_TO_ACCOUNT` (0x08000000)**.
2. The account gate (`:218-220`):
   ```cpp
   if ((item->IsBoundAccountWide() || item->IsWarbandBound()) && item->IsSoulBound()
       && player->GetSession()->GetAccountId() != receiverAccountId)
       if (!(item->IsBattlenetAccountBound() || item->IsWarbandBound())
           || !player->GetSession()->GetBattlenetAccountId()
           || player->GetSession()->GetBattlenetAccountId() != receiverBnetAccountId)
           → MAIL_ERR_EQUIP_ERROR / EQUIP_ERR_NOT_SAME_ACCOUNT
             (83, "Account-bound items can only be given to your own characters.")
   ```
3. Faction exemption (`:166`): `accountBound` = every attachment is account-bound, where a warbound item
   counts (`itemProto->HasFlag(ITEM_FLAG_IS_BOUND_TO_ACCOUNT) || item->IsWarbandBound()`), so the
   `MAIL_ERR_NOT_YOUR_TEAM` refusal is skipped.

Policy as the code makes it: **the gate is reachable only for a *soulbound* item that is also
template-account-bound**, and it then compares the receiver's **battle.net** account id
(`receiverBnetAccountId` = `auth.account.battlenet_account` via `Battlenet::AccountMgr::GetIdByGameAccountAsync`,
`MailHandler.cpp:334`). A warbound-but-not-soulbound item (fresh `197795`) is **not** gated at all: `IsSoulBound()`
is false, so the outer `&&` fails and the mail is accepted across battle.net accounts. `IsWarbandBound()` in
this gate is therefore only live for an item that is simultaneously soulbound and account-bound.

`Item.h` predicates used: `IsSoulBound()` = 0x1; `IsBoundAccountWide()` = template `ITEM_FLAG_IS_BOUND_TO_ACCOUNT`;
`IsBattlenetAccountBound()` = template `ITEM_FLAG2_BNET_ACCOUNT_TRADE_OK`; `IsWarbandBound()` = Bonding ∈
{BIND_WOW_ACCOUNT 1, BIND_BNET_ACCOUNT 8}, or Bonding 9 while `ITEM_FIELD_FLAG_CONVERTED_WARBOUND` (0x10) unset.

## Fixture

* Sender: client character **Kath** (guid 3, game account 1, bnet 1), GM.
* Recipient A (different battle.net → must be refused): **Levelbot** (guid 9, game account 6, bnet 2).
* Recipient B (same battle.net, different game account → must be accepted): **Amelia** (guid 2), moved to a new
  game account 3 by SQL (`INSERT INTO account (id,username,salt,verifier,expansion,battlenet_account,battlenet_index)
  VALUES (3,'1#2',UNHEX(REPEAT('00',32)),UNHEX(REPEAT('00',32)),11,1,2)` + `UPDATE characters SET account=3 WHERE guid=2`),
  then a worldserver restart so `sCharacterCache` sees it.
* Items (DB2 read): **247776** "Glowing Zangarshroom Cup" — `Bonding 9`, `Flags1 134287424` (has 0x08000000),
  `Flags2 139264` (has 0x20000) → warbound + template-account-bound + bnet-trade-ok; **197795** "Hoard of Draconic
  Delicacies" — `Bonding 8`, `Flags1 64`, `Flags2 24576` → warbound only, **not** template-account-bound.

## Step 1 — the mail gate: PARTIAL (UI driven to the Send button; verdict NOT obtained)

The client reached the world as **Kath**, opened the mailbox (right-click on the spawned mailbox gobject 32349),
opened the **Send Mail** compose frame, and an item was attached to attachment slot 1 entirely through the mail UI:

```
SELECT guid,itemEntry,owner_guid,count,flags,bag,slot FROM item_instance ii
  JOIN character_inventory ci ON ci.item=ii.guid WHERE ii.itemEntry=247776;
822453  247776  3  1  2097152  0  36            -- before: in Kath's backpack, NOT soulbound
```

* `C_Container.PickupContainerItem(0,2)` → `GetCursorInfo()=='item'` (client chat `CUR item`).
* `ClickSendMailItemButton(1)` → `GetSendMailItem(1)~=nil` true (client chat `ATT true`).
* `SendMailNameEditBox/Subject/Body:SetText(...)` set To=Levelbot, Subject=wbtest-fresh, Body=fresh.
* Screenshot `screens/20261006-101339-att4.png`: the warbound item in attachment slot 1, To = Levelbot.

**Why no verdict:** the hardware **Send click emitted no `CMSG_SEND_MAIL`.** After the click, `characters.mail`
still had max id 63 (no new row — `SELECT id,sender,receiver,subject,has_items FROM mail ORDER BY id DESC LIMIT 3`
→ 63,62,61), `mail_items` unchanged, and the worldserver `Server.log` grep for `SEND_MAIL|sending mail to|Levelbot`
returned nothing. The item stayed at `item_instance.flags 2097152`. `/run SendMail('Levelbot','wbtest-fresh','fresh
warbound')` from the chat is refused by the client: **"Interface action failed because of an AddOn"** (`SendMail` is
protected). After a `/reload` (to clear the taint) and an explicit `move 220 499` / `button left press` /
`button left release` on the Send button, still no packet. Pointer motion and world right-clicks work
(`client.sh click ... right` opened the mailbox); **protected UI button presses do not reach the client**, so the
refusal/acceptance split could not be observed. Consequence: with the item *not* soulbound, the code predicts the
send to Levelbot would have been **accepted** (gate skipped) — i.e. a fresh warbound item is not mail-gated — but
that prediction is `[INFERENCE]` from the predicate above, not a driven result.

## Step 2 — `ConvertToSoulbound` on equip: NOT-DRIVEN (data finding)

```
$ wow_db2 find ItemSparse --where Bonding=9
247776  Glowing Zangarshroom Cup          InventoryType=0  Flags1=134287424 Flags2=139264
253455  Unearthed Amani Sarcophagus Lid   InventoryType=0  Flags1=134287424 Flags2=139264
253473  Unearthed Amani Sarcophagus Base  InventoryType=0  Flags1=134287424 Flags2=139264
```

Exactly three Bonding-9 (`BIND_BNET_ACCOUNT_UNTIL_EQUIPPED`) items exist, and all three are `InventoryType 0`
(non-equippable). `ConvertToSoulbound()` has exactly one caller, `Player::VisualizeItem(uint8 slot, Item* pItem)`
(`Player.cpp:12102-12114`), reached only from the equip paths (`Player.cpp:11748`, `:11959`). With no equippable
Bonding-9 item in this build's DB2 the equip-time conversion cannot be fired in-game, so no `item_instance.flags`
delta (`|1`, `|16`) was produced. **No `Soulbound`+`CONVERTED_WARBOUND` transition was observed.**

## Step 3 — the trade refusal: NOT-DRIVEN

One client only; the bot pool was not driven to open a trade window. The `TRADE_STATUS_NOT_ON_TAPLIST` arm stays
read-and-compile fidelity.

## Still unproven

* No `characters.mail` / `mail_items` before/after for either recipient, no client refusal text.
* No equip-conversion `item_instance.flags` before/after.
* No trade window / `TRADE_STATUS_NOT_ON_TAPLIST` observation.

## Traps hit (next session)

* Wine restamps the reflinked prefix to build **22000** on first boot; the launcher then refuses. Fix: set
  `CurrentBuild`/`CurrentBuildNumber` = `26100` (+ ProductName/DisplayVersion) on **both**
  `HKLM\Software\Microsoft\Windows NT\CurrentVersion` and `…\Wow6432Node\…`, then restart the client container
  (no `wineserver` on PATH). The client container also had **no `/etc/machine-id`** — created.
* Adding a second game account to battle.net 1 makes the client show a **license picker** at login; select the
  lower list row with keyboard Down + Return (left-click row selection did nothing).
* To mail an item headlessly: right-click the mailbox gobject; open the **Send Mail** tab; attach with
  `C_Container.PickupContainerItem(bag,slot)` then `ClickSendMailItemButton(1)` (both work); set fields with
  `SendMail*EditBox:SetText`; the compose edit boxes steal keyboard focus, so every `/run` must be preceded by a
  click on the 3D world. The Send button's protected click is the wall — synthetic pointer presses do not fire it.

Screenshots: `screens/` (`…-mailui.png` inbox, `…-att4.png` attached + To set, `…-mailprobe.png` the API probe,
`…-sendclicked.png` the Send button with no packet).

## Retry (Main's diagnosis: the Send button was disabled because `EditBox:SetText` never resolved the
recipient name, so the click hit a disabled button)

Tested, and it did **not** yield a verdict either. The concrete findings:

* Frame introspection and the name-resolution fix could not be driven: the `/run` outputs did not come back
  (the compose frame's edit boxes steal keyboard focus; the world-click used to defocus closes the mail frame).
* A hardware-typed recipient was attempted but the click at the measured To:-box coordinate landed on the
  Friends micro-button because the mail frame had already closed.
* After reopening the mailbox, the **Inbox ↔ Send Mail tab did not switch** on three measured clicks
  (`click 131 517`, `click 90 523`, `click 138 518`), so the compose frame (obtained once earlier) could not be
  re-entered reliably.
* No attempt produced a `CMSG_SEND_MAIL`: `characters.mail` stayed at max id 63, `mail_items` unchanged,
  and the worldserver log held no `sending mail to` line. Item 822453 stayed in Kath's backpack
  (`item_instance.flags 2097152`).

Conclusion: **the mail path is not drivable with this headless client harness within the timebox** — the
protected Send action never emitted a packet, and the compose tab is not reliably clickable. Cases (a) the
`:166` cross-faction allowance (non-GM sender, warbound-not-soulbound 197795), (b) the same-battle.net
acceptance, and (c) the simulated post-`ConvertToSoulbound` `:218-220` gate
(`UPDATE item_instance SET flags = flags | 1 | 16`) were therefore **all NOT-DRIVEN**. Main's disabled-button
diagnosis is plausible but unverified.

## Retry 2 (macro / hardware-event route) - stopped at the timebox, but the diagnosis is now CONFIRMED

The `/run SendMail(...)` block is the protected-call-without-hardware-event block; the macro route was
attempted via the client's own WTF files (`WTF/Account/ACCOLEON/bindings-cache.wtf` +
`macros-cache.txt`) but could not be completed inside the timebox.

What this round did establish, from screenshots:

* **The compose frame's `Send` button is genuinely DISABLED** when the recipient was set only by
  `EditBox:SetText` - `20261006-101836-focus1.png` shows `Send` greyed beside an active red `Cancel`, and
  `20261006-101900-toamelia.png` shows the compose tab with an empty `To:` and the whole body box holding
  stray typed text. This confirms Main's disabled-button diagnosis: `SetText` never fires the client's
  name resolution, so the button never enables and a click on it emits nothing.
* **Hardware keyboard input cannot be aimed at the mail edit boxes.** A click at the visually-measured
  `To:` box centre (full framebuffer y~132) either landed in the *body* edit box (the typed text appeared
  there) or closed the frame outright; the mail frame's own on-screen geometry does not match the
  coordinates the screenshots imply, so the frames' rectangles must be read back from the client
  (`GetMouseFocus()`/`GetCenter()`) rather than measured off a screenshot. The one frame-geometry probe
  that was sent did not render its chat output in any captured shot.

Net: the dispatch never left the client, so `characters.mail` / `mail_items` are unchanged and the four
cases (a the `:166` cross-faction allowance, b the same-battle.net acceptance, c the simulated
post-`ConvertToSoulbound` `:218-220` gate, and the plain "does a send happen at all") remain **NOT-DRIVEN**.
The single remaining blocker is mechanical: getting one protected `SendMail` call to carry a hardware
event - either a bound macro invoked by a key press, or the compose frame driven at rectangles read back
from the client instead of measured from a screenshot.

## Retry 3 (SavedVariables read channel + tooltip trace + key-bound macro) - the mechanism is now DRIVEN

No source change (this is still an acceptance slice): the only edits are to the *slice's own copy* of
the harness addon and to SQL fixture rows. Everything below is read back from the client itself.

### 1. The read channel that finally works: a harness module + SavedVariables

`stacks/active/<slice>/client/_retail_/Interface/AddOns/WowTestHarness/` is the slice's own reflinked
copy, so it can be edited: add `Modules/WBMail.lua`, list it in `WowTestHarness.toc`, and the client
picks it up on the next `/reload` (no client restart, no new addon - `client.sh launch` parks every
non-harness addon in `Interface/AddOns.disabled`, so a *new* addon directory would never load).
The module registers `/wth mail <sub>` and **accumulates every line into `WowTestHarnessDB.mailprobe`**
from a second `PLAYER_LOGOUT` handler (Core's handler runs first and builds the table; the client
writes the global to disk after the handlers return). Read it out of the host copy directly:

```
python3 - <<'PY'
import re
p='stacks/active/<slice>/client/_retail_/WTF/Account/1#1/SavedVariables/WowTestHarness.lua'
t=open(p,encoding='utf-8',errors='replace').read()
m=re.search(r'\["mailprobe"\]\s*=\s*"(.*?)",?\s*\n\}', t, re.S)
print(m.group(1).replace('\\n','\n').replace('\\"','"').replace('\\\\','\\'))
PY
```

Chat prints from the same module *are* legible in a capture, but only in a crop: a whole 1280x720 PNG
is refused by the read tool (~1 MB), and a >~100 KB JPEG too - `magick <shot>.png -crop 760x250+0+400
+repage -resize 1200x -quality 62 /tmp/chat.jpg` gives a readable chat crop at ~40 KB.

### 2. Exact client geometry, read back instead of measured (this closes round 2's aiming failure)

`GetLeft()/GetTop()/GetCenter()` are **nil** for the mail frames (they are anchored point-to-point),
but `Region:GetBoundsRect()` returns `left,bottom,width,height` in UIParent root coordinates. Mapping
to compositor pixels, calibrated with two seat warps (`client.sh move X Y` then `/wth mail cursor`):

| seat warp | `GetCursorPosition()` |
|---|---|
| 60,60 | 64.00, 704.00 |
| 1220,660 | 1301.33, 64.00 |

so `UIParent` is 1365.33x768 UI units for the 1280x720 output and
**`pixel = cursorUI * 0.9375`, `pixel_y = 720 - cursorUI_y * 0.9375`**. `UIParent:GetEffectiveScale()`
is 1 and every mail frame's own scale is 1, so a frame's pixel rect is just its `GetBoundsRect()`
scaled and y-flipped. `MailFrameTab1`/`Tab2` for reference: `BR=27,188,83,42` / `BR=102,194,82,27`.

### 3. The mailbox: `showmail` is not enough; a right-click near pixel (190,145) opens it

`/wth mail showmail` (`ShowUIPanel(MailFrame)`) makes the frame **visible client-side**, but the server
then refuses the send: `MailHandler.cpp:72` is `if (!CanOpenMailBox(sendMail.Info.Mailbox)) return;` and
the packet's `Mailbox` is the GUID the client only gets from a real mailbox interaction - `showmail`
alone silently drops the packet (`CanOpenMailBox` returns false for a zero/unknown GUID).

The mailbox object was located with a **tooltip trace**: the module runs an `OnUpdate` poller that
records `GameTooltipTextLeft1..3` + `GetCursorPosition()` + `MailFrame:IsVisible()` whenever the tuple
changes, so a host-side cursor sweep (with and without right-clicks) leaves a map in the accumulator.
The first `mail=true` transition was logged at cursorUI `213,609` = **pixel (200,149)**; right-clicking
around pixel (165..200, 145..150) re-opens the frame reliably (the harness overlay is drawn over that
corner but does not eat clicks).

### 4. A key-bound macro *is* a hardware event - `MACRO <n>` is a real binding action

Driven, all from the addon (`/wth mail macro ...`):

```
CreateMacro ok=true idx=121          (or EditMacro(121) once it exists)
SetBinding F9 MACRO 121 ok=true
GetBindingAction F9=MACRO 121        <- read back
GetMacroBody=<the body>              <- read back
RunMacro (from addon) ok=true err=nil
```

`CreateMacro`/`SetBinding`/`RunMacro` are all callable from an addon, and **pressing F9 through
keyinject executes the macro body** (its `print()` appears in the chat frame) - so `MACRO <index>` is
the valid binding command these three rounds were looking for. The client persists an addon-created
character macro to `WTF/Account/1#1/Trinity/Kath/macros-cache.txt` as
`VER 3 0100000000000001 "wbmailsend" "134331"` + body + `END`, but it did **not** persist the F9 line
into `bindings-cache.wtf` (that happens at logout), so the binding must be re-set per session (which
`/wth mail macro` does).

**The remaining blocker is taint, not aiming or enablement:** the block popup names the addon
("WowTestHarness has been blocked from an action"), and with the body
`/run print("WBM-RAN") C_Container.PickupContainerItem(0,36) ...` only `WBM-RAN` printed - execution
stops at the first restricted call. A macro *created by* insecure code is tainted, so the hardware key
press does not launder it. Next-session fix (not tried here): write the macro into
`WTF/Account/<acct>/<realm>/<char>/macros-cache.txt` **while the client is stopped** (untainted, the
client's own file) and press the key - the binding half is proven above.

### 5. Fixture state found broken, and repaired (SQL only)

* The client never had the fixture item: `find 247776` scanned containers 0..12 and reported
  `bag 0 slots=16 items: 1:6948` - container 0 held only the hearthstone. DB-to-client mapping for
  the backpack is `client (0, N) <= DB (bag 0, slot N+34)` (hearthstone: DB slot 35 -> client slot 1),
  so the old fixture's "bag 0 slot 36" was client slot 2 - and the prior round's
  `PickupContainerItem(0,2)` did address the item, while this round's macro used `(0,36)`, an
  out-of-range slot, and silently did nothing.
* Worse, `item_instance.guid 822453` (entry 247776, owner 3, flags 2097152) **existed at 10:31 and was
  gone by 10:36** - `SELECT ... WHERE itemEntry IN (247776,197795)` returns nothing now, its
  `character_inventory` row is gone too, and `mail` is still `MAX(id)=63` with no new row
  (`mail_items` 61). No server log line explains it. Whatever removed it was *not* a dispatch.
* Repair (SQL, no source change): fresh `item_instance` rows `830001` = 197795 and `830002` = 247776
  (`count 1`, `flags 0`, i.e. not soulbound) with `character_inventory` rows for the sender;
  `DELETE FROM account_access WHERE AccountID=1` was also run so the sender is **not** a GM
  (`RBAC_PERM_TWO_SIDE_INTERACTION_MAIL` would otherwise make case (a) prove nothing).

### 6. Trap: a fresh launch of this slice's client lands on **Amelia**, not Kath

`client.sh launch` + the login flow of 2026-10-06 10:40 came up on the **license picker** for battle.net
1; `key Down` + `key Return` selects the *second* game account (id 3 = **Amelia**), then a
**Realm Selection** dialog appears that needs a click on the realm row and on `Okay`
(`click 648 186` twice, then `click 741 568`), and only then is `:8185` live and `enter-world` works.
`client.sh status`'s "in world" line reads `characters.online` for `CLIENT_ACCOUNT_ID=1` (Kath's
account), so it stays `NULL` even while Amelia is in the world - do not read that as "not in world".

### 7. Outcome of this round: no dispatch; all four cases still NOT-DRIVEN

The last attempt (2026-10-06 10:47) came up in the world on **Rayna** (guid 8, account 1 - the
non-GM account after the repair), while the repaired items were still on **Amelia** (the previous
launch's license choice), so `find 197795` found nothing and the macro sent nothing:
`mail` stayed at `MAX(id)=63`, `item_instance` 830001/830002 unmoved. The client was then stopped and
the fixture put in a state that no longer depends on which character the licence picker lands on:

| char | account / bnet | game acc | items (entry -> item_instance guid) | client slot |
|---|---|---|---|---|
| Amelia (2) | 3 / bnet 1 | `1#2` | 197795 -> 830001, 247776 -> 830002 | (0,10), (0,11) |
| Rayna (8) | 1 / bnet 1 | `1#1` | 197795 -> 830003, 247776 -> 830004 | (0,2), (0,3) |

Both are Alliance-side (`race 1`), non-GM (`account_access` has no row for account 1), and Havoctest
(guid 20, account 16, bnet 2, `race 10` Blood Elf / Horde) is cross-faction - so case (a) is a
one-step test once a send works at all.

Prepared but **not yet verified** (the client is stopped):
`WTF/Account/1#1/Trinity/<char>/macros-cache.txt` for **Rayna** and **Amelia** each hold
`VER 3 0100000000000001 "wbmail" "134331"` + body + `END`, with the body
`/run local p=C_Container.PickupContainerItem p(<slot>) ClickSendMailItemButton(1) SendMail("Havoctest","wbtest","x")`,
and `WTF/Account/1#1/bindings-cache.wtf` ends with `bind F9 MACRO 121`. The macro index 121 is the
client's own first *character* macro (that is what `CreateMacro(..., true)` returned and what
`SetBinding("F9","MACRO 121")` + a hardware F9 executed in-session); the file id scheme is
`0100000000000001`. A file-loaded macro is the one thing that should be untainted.

Recipe for the next session, in order (all steps except the last need no reload, and a `/reload`
closes the mail frame, so do not reload between the click and the key press):

1. `./client.sh slice346-warbound launch`; at the **licence picker** `key Down` + `key Return`; at
   **Realm Selection** `click 648 186` twice and `click 741 568`; then `enter-world`.
2. Note which character the client landed on (`client.sh status` -> "in world", or the unit tooltip);
   the items exist for Amelia and Rayna only.
3. Right-click around pixel (190,145) to open a real mailbox - verify with a shot (the frame's
   Inbox/Send Mail tabs must be drawn); `showmail` alone is not enough (`CanOpenMailBox`).
4. `./client.sh slice346-warbound key F9` (the key-bound macro), then read the server:
   `wow_stack op=logs slice=slice346-warbound grep='sending mail to|MAIL_ERR' match=count` and
   `SELECT id,sender,receiver,subject,has_items FROM mail ORDER BY id DESC LIMIT 3`.
5. Same flow for the other cases: 247776 -> Amelia (same bnet) is case (b); 197795 to Havoctest
   cross-faction is case (a); the simulated soulbound state for case (c) is
   `UPDATE item_instance SET flags = flags | 1 | 16 WHERE guid IN (830002,830004)` (still simulated,
   no equippable Bonding-9 item exists - `ItemSparse` Bonding 9 = 247776/253455/253473, all
   `InventoryType 0`).

What is still not driven: **any** `CMSG_SEND_MAIL` at all, therefore (a), (b) and (c).
