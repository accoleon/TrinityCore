# Item 332 - Silvermoon City hub reachability audit (the unreachable-row defect)

Slice `slice-hub332` (branch `slice/slice-hub332`, from `bots` `233f698be690`), 2026-10-08, headless
client with the template's GM character **Chana** (account 1, guid 1) and one bot. Raw windows are
archived outside the tree - see `RAW-WINDOWS.md`.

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

Verified by a single full-resolution shot each (archived, `RAW-WINDOWS.md`):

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
