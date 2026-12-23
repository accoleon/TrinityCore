# Item 1996: quest chests with only a personal loot id

- The loot rows alone are not enough for item 213157: it has an `Item.db2` row and no `ItemSparse` row, so
  `ObjectMgr::LoadItemTemplates` builds no template and the loot loader skips the row. The hotfixes
  `item_sparse` row gives it one. Item 192768 has its own `ItemSparse` row.
- `loot-rows.check`: 3 of 3 pass on the boot with both migrations.
- `ashenfold.stage`: one level 77 bot. `events.txt`: event rows of the bot staged before the `item_sparse`
  row (guid 95, empty loot) and after it (guid 96, six loots, step done, turn-in).
