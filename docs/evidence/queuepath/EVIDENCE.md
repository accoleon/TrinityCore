# EVIDENCE — slice `queuepath`: why the Dungeon Finder "never submits a join"

**Verdict: the client was never broken. The `Find Group` click was.** The humanleash slice's
six clicks were aimed ~16 px *above* the button — its own derived rule (`screen_y = image_y - 16`)
is wrong; in `visible` mode a click's screen position and the captured image are **1:1**. Pressing
the same button at its real position, in the same client, on the same stack, submits immediately:

```
CMSG_DF_JOIN [Player: Amelia Player-1-00000002, Account: 1] roles: 5, Dungeons: 1
SMSG_LFG_JOIN_RESULT [Player: Amelia Player-1-00000002, Account: 1] checkResult: 0 checkValue: 0
Player-1-00000002 joined (player), Members: Amelia. Dungeons (1): 1
SMSG_LFG_QUEUE_STATUS [Player: Amelia Player-1-00000002, Account: 1] state: Queued, dungeon: 1, ...
```

Both client-side causes the humanleash write-up proposed (a disabled button; the role API
disagreeing with the frame) are **falsified by measurement** below. The two-dungeon join of item
256's first attempt is a separate defect: the client keeps the previous session's dungeon ticks
(§3.2), which this slice reproduced (a *stale Wailing Caverns tick* survived two `/reload`s).

## 1. The slice and how it was driven

```
./stack.sh new queuepath --bots 2 --with-client --client-display visible     # via wow_stack op=new
  binary : TrinityCore rev. 0b45b463fb42 (bots branch)
  client : Xvfb 1280x720 + x11vnc on 127.0.0.1:5901 (visible), 165 third-party addons parked
./client.sh queuepath launch ; ./client.sh queuepath enter-world     # Amelia (guid 2, paladin 17)
TC> .bots chromietime Amelia cata                                     # before the first login
  Bot 'Amelia' is parked; Chromie Time 5 written for its next login
  Bot 'Amelia cata' is now in Chromie Time 5 - cata.
characters: 2 | Amelia | 17 | 1 | 2 | chromieTimeExpansionId 5     # the era fix took
```

The finder is opened from the client's own API (`/run ToggleLFDParentFrame()`); everything after
that is a **real mouse click** (`./client.sh queuepath click <x> <y> --force`). Readout: a throwaway
addon, `QPProbe` (source kept beside this file, `QPProbe.lua`; it lived only in the slice's
reflinked client tree and dies with `wow_stack op=rm queuepath`), which renders the client's own
frame state onto the WowTestHarness overlay surface every 2 s — the finder button by name and
rect, the four role buttons, the LFG state — plus the server log as ground truth.

## 2. Step by step (each action → its packet or its shot)

| # | action | what the server/client did | artefact |
|---|---|---|---|
| 0 | launch, `enter-world`, era fix, finder opened | `FIND ScenarioQueueFrameFindGroupButton en=true shown=true c=409,239 anc=ScenarioQueueFrame<ScenarioFinderFrame<GroupFinderFrame<PVEFrame<UIParent` — the button is **enabled** | `26-live-scan.png` |
| 1 | baseline packet census, before any click | `CMSG_DF_JOIN = 0`, `CMSG_DF_GET_SYSTEM_INFO = 30`, `CMSG_DF_GET_JOIN_STATUS = 12` — *exactly* the humanleash signature | — |
| 2 | click the `Type:` dropdown at (437,229) | the dropdown opens **under the click** → the capture is 1:1 | `29-type-dropdown.png` |
| 3 | click `Specific Dungeons` at (430,277) | `Type: Specific Dungeons` | `30-specific.png` |
| 4 | scroll the list to the Classic group | **stale `✓ Wailing Caverns`** (previous session's tick; the item-256 trap) | `31-scrolled.png` |
| 5 | click `Find Group` at (383,495) | `CMSG_DF_JOIN … roles: 5, Dungeons: 1` + `SMSG_LFG_JOIN_RESULT checkResult: 0`; client: *"You are now queued in the Dungeon Finder."* | `32-btnrect.png` |
| 6 | A/B control (one variable) | click at **(383,479)** → **no packet at all**; click at **(383,495)** → a second `CMSG_DF_JOIN … roles: 5, Dungeons: 1` | §4 |

The roles in the packet are the character's own logged-in state — `0x05` = `Leader|Healer`
(`SMSG_LFG_UPDATE_STATUS[Amelia] updatetype 25 roles: finder 0x05 (Healer, Leader), sent 0x05`).
**No `SetLFGRoles` call was made in this run.**

## 3. The first divergence from item 256's working path

### 3.1 Working path (item 256, `stacks/ameliawatch-logs-.../client-evidence/EVIDENCE.md`)

```
CMSG_DF_JOIN [Player: Amelia Player-1-00000002, Account: 1] roles: 8, Dungeons: 1
| Amelia | Player-1-00000002 | queued | Dps | selected 12 |
```

### 3.2 Failing path (humanleash, `stacks/humanleash-logs-.../`)

```
**zero** `CMSG_DF_JOIN` lines in `Server.log` after six clicks on the button (the LFG
conversation in the log is only `CMSG_DF_GET_SYSTEM_INFO` / `GET_JOIN_STATUS` /
`SMSG_LFG_PLAYER_INFO`), the button renders in its disabled style, and the addon's own state
agrees the character is not queued (`GetLFGMode(1) nil`).
```

That is data-plane-identical to this slice's **step 1** — same three opcodes, same zero joins,
`Mode(1)=nil` (`LFGRoles=true,false,true,false Mode(1)=nil LFGID=-`), same button art
(`30-specific.png` vs `20260929-225245-33-roles-clicked.png`: the two *Find Group* buttons are
pixel-indistinguishable; neither is disabled). The divergence is therefore not in the frame's
state at all: it is the **click position**, introduced by humanleash's own offset rule:

> "in `visible` mode the click offset is not the recipe's 'up to 15 px' in either direction but a
> **constant `screen_y = image_y - 16`**"

Applied to the button read at image y ≈ 495 that is 479 — **7 px above the button's top edge**
(§4), so `ScenarioQueueFrameFindGroupButton`'s OnClick never ran and the client had nothing to
send. The client-side gate humanleash inferred (`SetLFGRoles` vs the frame's role buttons) was
never reached, and is not needed to explain the silence.

### 3.3 The mapping, measured two ways

* **From the client's own cursor**: X pointer at screen (900,600) →
  `cursor=960,128  UIParent=1365.3x768 scale=1`. The UI space is `1280x720 x 1.0667`; converting
  back, the UI point maps to exactly screen (900,600). `shot` is 1280x705 = the game window at
  0,0 (game renders 1280x720 1:1, bottom 15 rows cropped by the window), so **image pixels are
  screen pixels** (`screen = image`, no ±16). Artefacts: `28-cursor900-600.png`, `27-panel-right.png`.
* **From the button's own rect** (`/run print` of the widget, chat read in `32-btnrect.png`):

```
BTN 341.50003051758 250.00001525879 135.00001525879 35.00001525879 true
     left                top               width             height          IsEnabled
```

  → in screen pixels (÷1.0667, y from the top = (768 − top)/1.0667): **x 320.2 … 446.7,
  y 485.6 … 518.5**, centre **(383, 502)**, `IsEnabled() = true`.

## 4. The A/B control (same state, two clicks 16 px apart)

State: `Type: Specific Dungeons`, one dungeon ticked, not queued, roles `0x05`. Log line numbers
are the slice's own `Server.log`:

```
3160| SMSG_LFG_UPDATE_STATUS [Player: Amelia ...] updatetype: 9, party false      <- click (383,495) while queued: "Leave Queue"
3161| SMSG_LFG_UPDATE_STATUS[Amelia] updatetype 9 roles: finder 0x00 (None), sent 0x00
      ...click at (383,479) - 16 px ABOVE the frame (the humanleash rule): NOTHING AT ALL...
3283| CMSG_DF_JOIN [Player: Amelia Player-1-00000002, Account: 1] roles: 5, Dungeons: 1    <- click (383,495): the frame's real centre
3288| SMSG_LFG_JOIN_RESULT [Player: Amelia Player-1-00000002, Account: 1] checkResult: 0 checkValue: 0
3289| Player-1-00000002 joined (player), Members: Amelia. Dungeons (1): 1
```

`grep -ac CMSG_DF_JOIN` over the whole log = **2**, at lines 2643 and 3283; a grep for any LFG
opcode between 3162 and 3282 finds none — the 479 click produced no packet, no status, nothing.
Since `GetTop() = 250`, the frame spans screen y 485.6…518.5: 479 is outside it, so the button
could not fire (WoW fires a Button's OnClick only inside its rect). This is the failing path,
reproduced and explained.

## 5. What this falsifies in the humanleash write-up

* **"the button renders in its disabled style"** — false: `IsEnabled() = true` while shown, and the
  art matches item 256's enabled button (`en=true shown=true` in `26-live-scan.png`).
* **"the role buttons … the frame's own 'can I queue?' check disagrees with the API"** — untested
  and unnecessary: this run queued with the *frame's own* roles (`0x05`) and no `SetLFGRoles` call.
  A dps-only role set is legal on the wire (item 256 sent `roles: 8`), so a role disagreement could
  not have produced *zero* packets either way — the packet is built and sent by the same function
  that this slice exercised. (Honest gap: `SetLFGRoles(false,false,false,true)` + a **correct** click
  was not run; §7.)
* **"a constant `screen_y = image_y - 16`"** — false; the capture is 1:1 (§3.3), and that rule is
  what missed the button. The "+16" measurement came from reading which *dungeon row* got ticked;
  the list's rows are ~15.5 px apart (measured: Deadmines 420, Ragefire 435, Shadowfang 450.7,
  Wailing Caverns 466 in `31-scrolled.png`), so a row misread by one is exactly a 16 px error.

## 6. Client quirks found on the way (each cost a probe; worth knowing upstream)

1. **An addon's `SlashCmdList` command does not reach this client's dispatch**: `/qpp` and `/wth`
   answered *"Type /help for a listing of a few commands."* while
   `type(SlashCmdList["QPPROBE"]) == "function"` and `SLASH_QPPROBE1 == "/qpp"`. `WowTestHarness`
   itself is unaffected only because its own probes are driven by events; its README's `/wth dump`
   path would need `"/run SlashCmdList[\"WOWTESTHARNESS\"](\"dump\")"` instead. (This is why every
   trigger in this slice is either `/run <Global>()` or a click.)
2. **A string value has no methods**: `("AB"):find` / `("AB"):lower()` raise *"attempt to call a
   nil value"* from inside any frame scan (the string metatable is stripped). Every string
   operation must be `string.find(s, …)`, `string.lower(s)`, … The harness code already does this
   (`string.lower(rest or "")` in `Core.lua`); my first panel did not.
3. **The X input focus can be lost silently** while the client keeps rendering: `xdotool` keys then
   go nowhere (`getactivewindow` is useless — there is no WM, so `_NET_ACTIVE_WINDOW` never
   answers), while **clicks still work** (XTEST pointer). `xdotool windowfocus $(xdotool search
   --name "World of Warcraft")` restores it. Any agent driving this client by keystroke must
   re-focus first; a click-driven path is immune.
4. **The chat edit box can be left open**, and then the next `type` sequence (Return, text, Return)
   sends an empty line and the text is lost — the reason `./client.sh <slice> type …` is unreliable
   in long sessions. A ~255-char edit-box limit silently truncates longer lines too.
5. **A frame's `GetLeft()/GetTop()` are UI units** (`UIParent` is 1365.3x768 here, i.e. x1.0667 of
   the 1280x720 game, `uiScale` 1): screen_x = left/1.0667, screen_y = (768 − top)/1.0667. That is
   the reliable way to aim at a widget; the *window* being 1280x705 does not shift coordinates at
   all (it only crops the bottom 15 rows).

## 7. Proposal (one file, one sentence)

**File: `tools/client-testing/addons/WowTestHarness/Modules/LFG.lua`.**
Add a `/wth queue <dungeonId>` command that clears the character's stale dungeon ticks, selects
exactly that dungeon id, sets the role through the frame's own role buttons
(`LFGQueueFrameRoleButtonDPS` …) rather than only through `SetLFGRoles`, and then presses
`ScenarioQueueFrameFindGroupButton` — falling back to a click at its own `GetLeft()/GetTop()`-derived
screen position (÷1.0667, y = (768 − top)/1.0667) — so a headless queue is one deterministic command
with no pixel table and no stale-selection trap.

*Why that file rather than `client.sh`:* the geometry gate's refusal message ("every coordinate
would be off") is what invited the hand-derived ±16 px rule, but a gate that accepts the
1280x705 window at 0,0 undecorated (it already reports `decoration_skew: [0,0]`) is a smaller,
separate change; the recipe fix — never hand-aim at a Blizzard button when the client can name it —
belongs where the LFG probes already live. If a `Client`-side fix is wanted too, the one-liner is in
`client.sh`'s `geometry_gate`: treat `origin_is_0_0 && decoration_skew == [0,0] && width == expected`
as exact and say the bottom rows are merely cropped, instead of refusing every `click` in `visible`
mode.

## 8. What is not proven

* The dps-only path (`SetLFGRoles(false,false,false,true)` + a correct click) was not run; the run
  queued with the login roles (`0x05`). Item 256's `roles: 8` join shows dps-only is legal, but this
  slice did not re-measure it.
* Humanleash's *first* attempt (their `20260929-224607`/`224618` shots) is not re-derived click by
  click; only their final state (two attempts, zero joins, same opcodes) is matched, and the
  mechanism is proven by the A/B pair rather than by replaying their exact six clicks.
* The click at (383,479) is proven to send nothing; that it was *exactly* their click point rests on
  their own quoted rule applied to the button's image position (y ≈ 495), not on a recorded
  coordinate.
* The stale `Wailing Caverns` tick (the two-dungeon join of item 256's first attempt) was
  reproduced as a *state* (`31-scrolled.png`); clearing it was not needed for this diagnosis and the
  item-256 trap itself remains for its owner.

## 9. Artefacts (kept by `wow_stack op=rm`)

`stacks/queuepath/client-evidence/`: `26-live-scan.png` (the button + role buttons by name and
rect), `27-panel-right.png`, `28-cursor900-600.png` (the cursor mapping), `29-type-dropdown.png`,
`30-specific.png` (Specific Dungeons vs humanleash's frame, side by side), `31-scrolled.png` (the
stale tick + rows), `32-btnrect.png` (the button rect + *"You are now queued"*).
`stacks/queuepath/tree/docs/evidence/queuepath/`: this file, `QPProbe.lua` (the readout addon),
`Server-window-tail.log`. The full server log is kept as `stacks/queuepath-logs-*/worldserver/Server.log`.
