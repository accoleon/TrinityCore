# Item 332 - Silvermoon City portal trainers (verified in slice slice-332-portal-trainers)

Change: `sql/updates/world/master/2026_10_08_09_world_silvermoon_portal_trainers.sql`
- `trainer` 900001 (Magistrix Narinth 239673) / 900002 (Archmage Celindra 261304)
- `trainer_spell` 27 rows for 900001, 2 for 900002
- `creature_trainer` (239673,900001,38477,0) and (261304,900002,42681,0)
- `gossip_menu_option` (38477,-3847700,0,...,3,'Please teach me.',8442,...) and (42681,-4268100,0,...)
- `creature_template.npcflag` = 17 (GOSSIP|TRAINER) for 239673, 261304

## Tier 1 - server side

`wow-sql-migration check --tree stacks/active/slice-332-portal-trainers/tree` ->
```
world files=188 applied=187 pending=1 newest=2026_10_08_08_world_six_maps_entry_content.sql
verdict: ok
```

Worldserver boot log (slice Server.log):
```
>> Applying update "2026_10_08_09_world_silvermoon_portal_trainers.sql" 'F23EBED'...
```

DB read-back (slice `world`):
```
Id     Type Greeting  VerifiedBuild
900001 0    Welcome!  69497
900002 0    Welcome!  69497

TrainerId n  money
900001    27 5987400
900002    2  336000

CreatureID TrainerID MenuID OptionID
239673     900001    38477  0
261304     900002    42681  0

MenuID GossipOptionID OptionID OptionNpc OptionText         OptionBroadcastTextID VerifiedBuild
38477  -3847700      0        3         Please teach me.   8442                 69497
38477  132678        1        0         Lor'themar has allowed us to stay in the city for the time being. We'll need access to your portals.  0  66263
42681  -4268100      0        3         Please teach me.   8442                 69497

entry  npcflag
239673 17
261304 17

name
2026_10_08_09_world_silvermoon_portal_trainers.sql
```

Spell sets:
```
900001: 3563,3566,3567,11417,11418,11420,32267,32272,35715,35717,49358,49361,53140,53142,88344,88346,132626,132627,176242,176244,224869,281402,281404,344587,344597,1259190,1259194
900002: 1259190,1259194
```

Loader cleanliness (no `references non-existing` for any new id):
```
Server.log  re \b(239673|261304|900001|900002|1259194|1259190|38477|42681)\b  -> count 0
DBErrors.log same regex -> exit=1 (0 matches)
```

## Tier 1 - client (interact keybinding + pinned-frame read)

The harness `ui_sel_*` bar group reads a pinned frame's screen rect. Pin `GossipFrame`, then
`INTERACTTARGET` on the target opens the menu:

```
./client.sh <slice> read
{... "ui_sel_x": 15, "ui_sel_y": 109, "ui_sel_w": 317, "ui_sel_h": 465}
```
=> GossipFrame is shown for 239673 (Magistrix Narinth).

Menu content, read back from the client's own gossip API via the harness journal:
```
1 Please teach me. / 2 Lor'themar has allowed us to stay in the city for the time being. We'll need access to your portals. /
```
=> the trainer option ("Please teach me.") is option **1**, the authored flavour line is present as option 2.

Selecting option 1 (`SelectGossipOption(1)`, the same code path the option button's OnClick calls)
shows the trainer frame; pinned `ClassTrainerFrame`:
```
{... "ui_sel_x": 15, "ui_sel_y": 109, "ui_sel_w": 317, "ui_sel_h": 398}
```
(before the selection the pin read 0,720,0,0 = hidden). Screenshots: `gossip-open.png`, `trainer-frame.png` - **archived outside the tree** (the tree's `docs/evidence/` may not gain raw windows), cited by repo-relative path and md5 in `RAW-WINDOWS.md`.

## Not proven (blockers)
- ~~The trainer spell LIST for a Mage (Tier 2)~~ - **closed by Tier 2 below** (2026-10-08, slice
  `slice-332-portal-mage`): a Mage was logged in and the client read 27 rows at Narinth and exactly 2
  at Celindra.
- A literal mouse click on the gossip option button: the option-list child's rect was obtained
  (`GossipFrame` child 5 = `18.75,165,307.5,384.4`), but clicks at `(169,185)` and `(169,530)`
  left the frame open (`ui_sel_hover` = 1 both times, so the cursor was over the frame, not on the
  button). The frame was driven with `SelectGossipOption(1)` instead - the same call the option
  button's OnClick makes) and the trainer frame opened from it.

## Tier 2 - the Mage list (2026-10-08, slice `slice-332-portal-mage`)

The last unproven link: `Trainer::SendSpells` (`src/server/game/Entities/Creature/Trainer.cpp`) drops
every spell failing `player->IsSpellFitByClassAndRace(spellId)`, so the earlier slice's Warrior saw an
empty frame. A Mage must see the whole set.

### How the Mage was put in world
1. `UPDATE characters.characters SET account=1, level=90, map=0, position_x=..., WHERE guid=10` -
   **Everard** (the world's only Mage, class 8, race 1) was moved onto the client's game account
   (`1`) and raised to 90 so no row is greyless-but-unusable. The account-1 Warrior characters were
   moved to account 7 so Everard is the account's only character and the list auto-selects him.
2. Parked on Narinth's terrace (8553.13 -4816.5 45.5462) by SQL while offline, then `enter-world`.
3. Gossip: the account carries **no** `INTERACTTARGET` binding, so `/run SetBinding("F","INTERACTTARGET")
   SaveBindings(2)` first (the binding is in `bindings-cache.wtf` from then on;
   `GetBindingAction('F')` -> `INTERACTTARGET`, checked). `/target Magistrix Narinth` +
   a single `f` key press opens `GossipFrame`; `SelectGossipOption(1)` is the option button's own
   OnClick path and opens the trainer frame.
   **Overlay and clicks:** the harness overlay (`/wth overlay`, a 1180x300 box at TOOLTIP strata
   anchored TOPLEFT) was never measured to swallow a click - its frame is created without
   `EnableMouse(true)` (`tools/client-testing/addons/WowTestHarness/Modules/Overlay.lua`) and the
   harness's own Screen bar documents itself as a TOOLTIP-strata overlay that ignores the mouse, so the
   interference was never established; the option was selected with `SelectGossipOption(1)` (the option
   button's own OnClick path), not a click.

### The read method
The trainer frame is a scrolling list and renders only ~4 rows at a time, so the *frame* alone can
never show 27 rows. The read is the client's own trainer API, printed to the chat frame and captured
from the screen with `grim` (the client is headless; a crop is the read):

```lua
GetNumTrainerServices()                        -- the count
select(1, GetTrainerServiceInfo(i))            -- the row's drawn name, i = 1..count
```

Full-window captures: `narinth-mage-list.png` (the frame), `celindra-mage-list.png`; the chat row dumps
are `rows1.png` (rows 1-14), `r1_10.png` (1-10), `r20_27.png` (20-27), `r23_26.png` (23-26),
`all27.png`. All archived outside the tree (see `RAW-WINDOWS.md`).

### Magistrix Narinth (239673, trainer 900001) - **27 rows**

`GetNumTrainerServices()` = **27**. Rows as drawn:

| # | name | # | name | # | name |
|---|---|---|---|---|---|
| 1 | Portal: Orgrimmar | 10 | Teleport: Undercity | 19 | Portal: Dazar'alor |
| 2 | Portal: Silvermoon (Burning Crusade) | 11 | Teleport: Dalaran - Broken Isles | 20 | Portal: Shattrath |
| 3 | Portal: Stonard | 12 | Teleport: Dalaran - Northrend | 21 | Portal: Tol Barad |
| 4 | Portal: Thunder Bluff | 13 | Teleport: Dazar'alor | 22 | Portal: Vale of Eternal Blossoms |
| 5 | Portal: Undercity | 14 | Teleport: Shattrath | 23 | Portal: Warspear |
| 6 | Teleport: Orgrimmar | 15 | Teleport: Tol Barad | 24 | Teleport: Oribos |
| 7 | Teleport: Silvermoon (Burning Crusade) | 16 | Teleport: Vale of Eternal Blossoms | 25 | Portal: Oribos |
| 8 | Teleport: Stonard | 17 | Teleport: Warspear | 26 | **Portal: Silvermoon City** |
| 9 | Teleport: Thunder Bluff | 18 | Portal: Dalaran - Northrend | 27 | **Teleport: Silvermoon City** |

Row 26 read `16g 80s Requires: Level 68`, row 27 `16g 80s Requires: Level 80` (both read; no purchase
is recorded). Set-equal to the retail expectation of 27 (the two Silvermoon City spells,
1259190 / 1259194, are present as rows 26/27).

### Archmage Celindra (261304, trainer 900002) - **exactly 2 rows**

`GetNumTrainerServices()` = **2**, and the frame draws exactly those two:

```
Portal: Silvermoon City     16g 80s   Requires: Level 68
Teleport: Silvermoon City   16g 80s   Requires: Level 80
```

Matches the retail expectation of exactly {1259190, 1259194}.

### Finding: 261304's spawn is not reachable in game

The spawn the migration writes for Celindra (8564.36 -4817.12 **71.7624**) has **no floor** at that
x,y: a character teleported there falls to **z = 45.6458** (`characters` row after `saveall`), i.e.
~26 yd below her, outside `INTERACTTANCE` - `INTERACTTARGET` then does nothing while her nameplate
still draws (within 40 yd) and the target frame is fine. That is why the first attempt to interact
with her at the authored position failed; Narinth (z 45.5462, on the terrace) interacted first try.

To finish the read, Celindra was moved to the terrace next to Narinth
(8553.13 -4819.5 45.5462) with a **slice-local** `creature` UPDATE + a worldserver restart
(`creature` spawns are only loaded at boot; `.reload` has no spawn reload). The trainer rows come from
`creature_trainer` / `trainer_spell`, not the spawn, so the client list read is unaffected - but the
authored spawn itself is worth a follow-up: at 71.7624 the NPC is 26 yd above anything a player can
stand on.
