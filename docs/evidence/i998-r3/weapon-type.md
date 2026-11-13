# Weapon-type refusals (item 998, run 3)

`SPELL_FAILED_EQUIPPED_ITEM_CLASS` on Soul Cleave 228477, Fracture 263642 (via Demon's Bite 344859),
Revenge 6572 and Devastate 20243 comes from **broken weapons**, not from the framework's gear choice.

Requirement (`wowdb2 find SpellEquippedItems --where SpellID=N`):

| spell | EquippedItemClass | EquippedItemSubclass mask | subclasses |
|---|---|---|---|
| 228477 Soul Cleave | 2 | 8833 | 0 axe, 7 sword, 9 warglaives, 13 fist |
| 263642 Fracture | 2 | 8833 | same |
| 344859 Demon's Bite | 2 | 174067 | almost every weapon |
| 6572 Revenge | 2 | 8337 | 0 axe, 4 mace, 7 sword, 13 fist |
| 20243 Devastate | 2 | 8337 | same |

Equipped (after `saveall`, `character_inventory` bag 0 slots 15/16 joined to `item_instance`):

| bot | slot 15 | slot 16 | durability |
|---|---|---|---|
| Elrond (Vengeance) | 3850 (class 2 subclass 7, sword) | 157637 (class 2 subclass 7, sword) | 0 / 0 |
| Halsey (Protection) | 58905 (class 2 subclass 4, mace) | 157654 (class 4 subclass 6, shield) | 0 / 0 |
| Scdhbjkyufj (Protection) | 2848 (class 2 subclass 4, mace) | 157654 (shield) | 45 / 48 |

Both broken bots carry a weapon whose subclass is in the mask. `Spell::CheckItems` ->
`Player::HasItemFitToSpellRequirements` reads the hands through `Player::GetUseableItemByPos`, which
skips a broken item (durability 0), so the requirement finds no weapon. The bots run the Stormwind
Stockade in a loop (`Bot.Dungeon.QueueWithoutPlayer`) and die there; nothing in the dungeon loop
repairs: the framework's repair is the questing vendor detour (`BotVendorMgr`, `Bot.Vendor.RepairBelowPct`,
roadmap item 571, phase 1 "opportunistic repair"; its next phase is "critical trips").
