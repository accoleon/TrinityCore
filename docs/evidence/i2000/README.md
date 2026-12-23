# Item 2000: a quest object whose use spell loots a quest-bound item

- Spell 452938 (gameobject 451642) is SPELL_EFFECT_LOOT with MiscValue 125270; `spell_loot_template` had no such
  entry. Item 224550 has an `Item.db2` row and no `ItemSparse` row, so the loot row also needs an `item_sparse` row.
- `placard.stage`: one level 77 bot at the placard, objective 450491 at 0 and the other four done by the stage file.
- `events.txt`: the bot's Guide events: the click, objective 450491 from 0 to 1, step 385 done, the turn-in.
- `placard.check`, `check-output.txt`: 10 of 10 pass. The item count was read after the turn-in.
