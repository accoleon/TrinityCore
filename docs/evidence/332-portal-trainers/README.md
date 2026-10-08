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
- The trainer spell LIST for a Mage (Tier 2): the client character (Rayna, account 1) is a Warrior and
  no Mage character exists on the client's game account; the Mage routes were not completed before
  the time box.
- A literal mouse click on the gossip option button: the option-list child's rect was obtained
  (`GossipFrame` child 5 = `18.75,165,307.5,384.4`), but clicks at `(169,185)` and `(169,530)`
  left the frame open (`ui_sel_hover` = 1 both times, so the cursor was over the frame, not on the
  button). The frame was driven with `SelectGossipOption(1)` instead - the same call the option
  button's OnClick makes - and the trainer frame opened from it.
