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
