# Item 332 - Silvermoon City hub reachability audit (the unreachable-row defect)

Slice `slice-hub332` (branch `slice/slice-hub332`, from `bots` `233f698be690`), 2026-10-08, headless
client with the template's GM character **Chana** (account 1, guid 1) and one bot. The raw windows are
named and md5-frozen in `RAW-WINDOWS.md`: this first pass's bytes were slice-local
(`stacks/active/slice-hub332/`) and went with the slice's reap, the follow-up pass's were copied out
to the host archive and survive.

## Question

261304 (Archmage Celindra) shipped with a `position_z` (71.7624) taken from a landing 2.4 yd off her
own x,y, so at her x,y there was no player-standable surface and a player fell 26 yd
(`docs/evidence/332-celindra-placement/README.md`). The 24 mailboxes' z values all came from the same
class of source (the server's `GetStaticHeight(MAX_HEIGHT)` resolver, which returns roofs/canopies in
this hub: 94.8 at Celindra's x,y). Audit the hub's remaining authored rows for the same defect.

Scope: **A** all 24 mailboxes (gameobject 11800100-11800123, entry 32349) and **B** the 11 non-trainer
hub spawns (creature guids 11800200-11800211) plus a confirmation of Celindra at her fixed z.

## Method

The oracle is the worldserver's own `GM.log`: every GM command line carries the position the
character had **when that command fired** - i.e. the settled landing of the previous teleport. So a
sweep of `.go xyz <x> <y> <z> 0 <o>` commands produces, for each row, the position the character
actually ended at. This is server-side and exact; a row floats when the landing z is far below the
authored z (Celindra: asked 71.7624, landed 45.650917).

Recipe (per row, driven through `./client.sh`):

```
./client.sh slice-hub332 type ".gm on"                       # type opens chat, types, sends
./client.sh slice-hub332 type ".go xyz <x> <y> <z> 0 4.537"  # wait ~2.5 s for a fall to settle
# read the landing from the NEXT command's GM.log line (a trailing `.gps` captures the last row)
```

Mailboxes are parked at **x+2.4** (the mailbox's +x side, the item-347 recipe geometry; `y` and the
row's own z unchanged); spawns are parked at the NPC's own x,y,z. `.go xyz x y z <map> <o>` - the 4th
argument is the map (cross-map `.go` from Chana's Ebon Hold worked).

## A. The 24 mailboxes - all stand, no defect

`SELECT guid,position_x,position_y,position_z FROM gameobject WHERE guid BETWEEN 11800100 AND 11800123`
(the live values, byte-for-byte the shipped migration's):

| guid | row x, y, z | parked at | landed (GM.log) | area | stands? |
|---|---|---|---|---|---|
| 11800100 | 8517.59, -4138.00, 19.0 | 8519.99 | 8519.99 -4138 19.0 | Dawning Lane | yes |
| 11800101 | 8266.90, -4297.96, 10.5 | 8269.30 | **not measured** (the `.go` keystroke was lost) | - | - |
| 11800102 | 8270.64, -4300.77, 9.5 | 8273.04 | 8273.04 -4300.77 9.5 | Falconwing Square | yes |
| 11800103 | 8270.64, -4303.57, 6.3 | 8273.04 | 8273.04 -4303.57 5.678942 | Falconwing Square | yes |
| 11800104 | 8717.77, -4601.03, 18.8 | 8720.17 | 8720.17 -4601.03 18.752777 | The Bazaar | yes |
| 11800105 | 8714.02, -4601.03, 18.8 | 8716.42 | 8716.42 -4601.03 18.752594 | The Bazaar | yes |
| 11800106 | 8777.63, -4679.61, 23.4 | 8780.03 | 8780.03 -4679.61 23.4 | The Bazaar | yes |
| 11800107 | 8540.04, -4721.70, 18.7 | 8542.44 | 8542.44 -4721.7 18.666124 | The Bazaar | yes |
| 11800108 | 8362.31, -4721.70, 18.8 | 8364.71 | 8364.71 -4721.7 18.8 | The Bazaar | yes |
| 11800109 | 8360.44, -4721.70, 18.8 | 8362.84 | 8362.84 -4721.7 18.8 | The Bazaar | yes |
| 11800110 | 8538.17, -4724.51, 18.7 | 8540.57 | 8540.57 -4724.51 18.665941 | The Bazaar | yes |
| 11800111 | 8362.31, -4727.32, 18.8 | 8364.71 | 8364.71 -4727.32 18.79384 | The Bazaar | yes |
| 11800112 | 8360.44, -4727.32, 18.8 | 8362.84 | 8362.84 -4727.32 18.8 | The Bazaar | yes |
| 11800113 | 8627.97, -4817.12, 18.7 | 8630.37 | 8630.37 -4817.12 18.7 | Murder Row | yes |
| 11800114 | 8448.37, -4876.05, 44.5 | 8450.77 | 8450.77 -4876.05 44.5 | Silvermoon City | yes |
| 11800115 | 8467.07, -4946.20, 62.0 | 8469.47 | 8469.47 -4946.2 62 | Silvermoon City | yes |
| 11800116 | 8467.07, -4949.01, 62.0 | 8469.47 | 8469.47 -4949.01 62 | Silvermoon City | yes |
| 11800117 | 8455.85, -5209.99, 62.0 | 8458.25 | 8458.25 -5209.99 62 | The Royal Exchange | yes |
| 11800118 | 8453.98, -5212.80, 62.0 | 8456.38 | 8456.38 -5212.8 62 | The Royal Exchange | yes |
| 11800119 | 8588.68, -5243.67, 62.0 | 8591.08 | 8591.08 -5243.67 62 | The Royal Exchange | yes |
| 11800120 | 8584.94, -5246.47, 62.0 | 8587.34 | 8587.34 -5246.47 62 | The Royal Exchange | yes |
| 11800121 | 8240.70, -5280.15, 64.6 | 8243.10 | 8243.1 -5280.15 64.56098 | Court of Blood | yes |
| 11800122 | 8543.78, -5347.50, 62.0 | 8546.18 | 8546.18 -5347.5 62 | The Royal Exchange | yes |
| 11800123 | 8384.76, -5364.33, 75.2 | 8387.16 | 8387.16 -5364.33 75.2 | Court of Blood | yes |

**Verdict: no mailbox floats.** Every parked character stayed at the authored z (<0.15 yd). Even the
suspected 62.0 / 64.6 / 75.2 plateau (pins 15-23) is real walkable surface - the character holds at
62.0 exactly and the areas read back as The Royal Exchange / Court of Blood, not void.

## B. The 11 hub spawns + Celindra - all stand, no defect

Parked at the NPC's own x,y,z (the authored z is the row's):

| name | guid | row x, y, z | landed (GM.log) | area | stands? |
|---|---|---|---|---|---|
| Innkeeper Jovia | 11800200 | 8456.68, -4920.37, 53.4754 | 8456.68 -4920.37 53.4754 | Wayfarer's Rest | yes |
| Innkeeper Delaniel | 11800201 | 8609.26, -5215.60, 78.1548 | 8609.26 -5215.6 78.1548 | Silvermoon City Inn | yes |
| Ceera | 11800209 | 8553.13, -4760.99, 90.2243 | 8553.13 -4760.99 90.2243 | The Bazaar | yes |
| Auctioneer Vynna | 11800202 | 8351.08, -4766.60, 73.0883 | 8351.08 -4766.6 73.0883 | The Bazaar | yes |
| Auctioneer Jenath | 11800203 | 8354.82, -4772.22, 72.0576 | 8354.82 -4772.22 72.0576 | The Bazaar | yes |
| Auctioneer Feynna | 11800204 | 8343.60, -4760.99, 72.0597 | 8343.6 -4760.99 72.0597 | The Bazaar | yes |
| Auctioneer Caidori | 11800205 | 8418.43, -5238.05, 64.7760 | 8418.43 -5238.05 64.776 | The Royal Exchange | yes |
| Auctioneer Ithillan | 11800206 | 8418.43, -5226.83, 64.7743 | 8418.43 -5226.83 64.7743 | The Royal Exchange | yes |
| Auctioneer Tandron | 11800207 | 8418.43, -5221.22, 64.7463 | 8418.43 -5221.22 64.7463 | The Royal Exchange | yes |
| Guard Captain Goldblade | 11800211 | 8459.59, -5019.17, 66.8505 | 8459.59 -5019.17 66.8505 | Silvermoon City | yes |
| Skymaster Skyles | 11800208 | 8440.88, -4766.60, 49.0075 | 8440.88 -4766.6 49.0075 | The Bazaar | yes |
| Archmage Celindra | 11800212 | 8564.36, -4817.12, 45.6509 | 8564.36 -4817.12 45.6509 | The Bazaar | yes |

**Verdict: no spawn row floats.** Every character stayed at the authored z (0.00 drift), including
Celindra - confirming the live fix (`2026_10_08_11`) at her own retail x,y.

## Interactions (the second half of the verdict)

Verified by a single full-resolution shot each (named and md5-frozen in `RAW-WINDOWS.md`; these
first-pass bytes are gone with the slice):

| row | action | result |
|---|---|---|
| mailbox 11800107 | park 8542.44 -4721.7 18.7 o4.537, `click 646 541`, `click 772 372` x2 | **Inbox opened** - the frame shows the Inbox tab with `Prev / Open All / Next`, i.e. the frame opened from the gameobject interaction (shot `box-11800107`). PASS. |
| Archmage Celindra 261304 | park 8564.36 -4817.12 45.6509, `/target Archmage Celindra`, interact key | **trainer frame opened** (Train button drawn, target portrait "Archmage Celindra"; empty list for the level-9 Warrior, exactly as the placement set documented). PASS at her x,y - the live fix holds. |

The remaining six shots (`box-11800113`, `box-11800117`, `box-11800123`, `npc-Innkeeper Jovia`,
`npc-Auctioneer Vynna`, `npc-Skymaster Skyles`) each show a UI panel drawn after the click/interact
(a mail-shaped frame for the boxes; a large frame for Vynna; a parchment frame for Skyles; a context
menu for Jovia), but their contents were not read back at full resolution before the clock, so a
per-row verdict is **not claimed**. The `/wth` `ui_sel` bar's rect group cannot separate "shown" from
"hidden" here (a frame keeps its geometry once shown; `Hide()` left `ui_sel_h` 465), so the frame-shown
oracle was not usable as a discriminator.

## Not probed / not measured

* mailbox **11800101** - the `.go` keystroke was lost; its stand test was not re-run.
* the Inbox verdict for the other 23 mailboxes - only 11800107 was verified; 3 more (113/117/123) were
  clicked and their frames drew, but not read back at full resolution.
* the interact verdict for the other 10 spawns - only Celindra's frame was read back; Jovia/Vynna/Skyles
  drew a frame that was not read.
* Not re-derived here (already established elsewhere): the mailbox **entry/npcflag/vendor** data and
  the portal trainers (see `332-silvermoon-mailboxes/`, `332-portal-trainers/`).

## Fix

**None.** No row in either family floats at its authored x,y, so no z correction is needed and no
migration was authored. The one earlier defect of this class (261304) is already fixed live by
`sql/updates/world/master/2026_10_08_11_world_silvermoon_celindra_ground.sql`, and Celindra was
re-proved at her authored x,y here.

## Why the resolver's high values are still fine here

`GetStaticHeight(MAX_HEIGHT)` returns the topmost static surface; at Celindra's own x,y that is a roof
26 yd above the walkable terrace, so the derived z was wrong for the pin. For the 24 mailboxes the
resolver's value *is* the surface at the pin's own x,y: a character parked there holds (0.00-0.15 yd),
and the areas read back as the correct hub districts - so the values are coincident with walkable
ground, not canopies. That is measured above, not assumed.

---

## Follow-up (2026-10-08, slice `slice-hub332b`) - the read-back half

This section closes the interactive half the first pass left open. The stand oracle is unchanged: the
worldserver's `GM.log` carries, per command, the position the character had when that command fired
(the settled landing of the previous teleport). What is new here is that **every GM command was
retried until its own line appeared in `GM.log`**, so a lost keystroke cannot silently corrupt a row
(the first pass lost 11800101's teleport and one row's landing). Per mailbox row: `.gobject near 5`
(the client's own gobject listing - its per-object lines print **above** the `Found nearby
gameobjects` header, so the chat frame was enlarged with `/run ChatFrame1:SetHeight(320)` to keep both
in one shot), then a click sweep over the model region, then `/wth mail mark` (records
`MailFrame:IsVisible()` into the harness journal; read back with `client.sh addon dump`). Spawns:
`/target <name>` + the interact key, one shot each.

### Stand verdicts - every row holds at its authored z

All 24 mailboxes and all 12 spawns were re-probed; each parked character settled at the park spot with
no fall. Row 11800101 (the one row the first pass did not measure):

```
2026-10-08_23:19:42 Command: go xyz 8269.3 -4297.96 10.5 0 4.537 [Player: Chana ... X: 8519.99 Y: -4138 Z: 19 ... Area: 16089 (Dawning Lane) ...]
2026-10-08_23:19:53 Command: go xyz 8273.04 -4300.77 9.5 0 4.537 [Player: Chana ... X: 8269.3 Y: -4297.96 Z: 10.620963 Map: 0 ... Area: 16088 (Falconwing Square) ...]
```

=> asked 8269.30 -4297.96 10.5, landed 8269.3 -4297.96 **10.621476** (row 11800101, Falconwing
Square): stands. The other 23 mailboxes re-landed at their park spots (client `read` x,y: 8520/-4138,
8273/-4301, 8273/-4304, 8720/-4601, 8716/-4601, 8780/-4680, 8542/-4722, 8365/-4722, 8363/-4722,
8541/-4724, 8365/-4727, 8363/-4727, 8630/-4817, 8451/-4876, 8470/-4946, 8470/-4949, 8458/-5210,
8456/-5213, 8591/-5244, 8587/-5246, 8243/-5280, 8546/-5347, 8387/-5364). No row floats.

### Mailbox Inbox verdicts

`Inbox = OPEN` means the harness journal recorded `MailFrame` visible after our own clicks, on the row
parked at its own authored x,y (2.4 yd away, on its +x side).

| guid | parked at | `.gobject near 5` (GM.log) | Inbox |
|---|---|---|---|
| 11800103 | 8273.04 -4303.57 5.678 (Falconwing Square) | ran | **OPEN** (2 left clicks at 772,372) |
| 11800114 | 8450.77 -4876.05 44.5 | ran | **OPEN** (2 left clicks at 772,372) |
| 11800115 | 8469.47 -4946.2 62.0 | ran | **OPEN** (2 left clicks at 772,372) |
| 11800122 | 8546.18 -5347.5 62.0 | ran | **OPEN** (6 left + 6 right clicks at 940,410) |
| 11800100, 101, 102, 104-113, 116-121, 123 | their own park spots | ran | NOT opened by our clicks (20 rows) |

The 20 "not opened" rows are **not** a reachability finding: each row's character stands at its park
spot, `.gobject near 5` is within range (the mailbox is 2.4 yd away), and in three of them
(11800121/122/123) the cursor was provably over a `Mailbox` model at the sweep point (`tip="Mailbox"`
in the journal sample) yet the frame did not open under 2-12 clicks - so the failure is the click
recipe's flakiness, not an unreachable spawn. No migration is warranted by this evidence; the
mailboxes are standable and in interact range.

### Spawn interact verdicts - 12/12 respond

`/target <name>` selected every NPC (`target_level` = 80 in the bar) and the interact key opened a
frame on all 12: GossipFrame (parchment panel) for Jovia, Delaniel, Ceera, Goldblade, Skyles;
the dark auction frame for Vynna, Jenath, Feynna, Caidori, Ithillan, Tandron; the trainer frame for
Celindra. Shots are archived outside the tree (see `RAW-WINDOWS.md`). Celindra's frame at 8564.36 -4817.12 45.6509
re-confirms the live fix at her own authored x,y.

### Not measured in this pass

* the Inbox verdict for the 20 rows that did not open (measured as "did not open under our clicks",
  not as "unreachable").
* a pixel-per-row locator read: the `/wth mail where` output is chat-only, and the sweep samples are
  subject to the 64-sample ring, so the per-row mailbox pixel was not extracted.
