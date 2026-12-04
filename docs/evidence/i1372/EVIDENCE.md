# i1372 - Midnight Season 2 item upgrade with crests

Slice `slice-i1372`, worldserver at the commit that adds `Spell::EffectIncreaseItemBonusListGroupStep`.

## What the client does

- `INTERACTTARGET` on Cuzolth 219225 (npcflag `UNIT_NPC_FLAG_2_ITEM_UPGRADE_MASTER` only, no gossip) opens
  `ItemUpgradeFrame` client side; no client packet reaches the server (opcode trace).
- `C_ItemUpgrade.GetItemUpgradeItemInfo()` is filled from DB2 alone: Bloodthorn Burnous at bonus 12833 reads
  Champion 1/6, ilvl 292 (292-308), next rank +3 for 20 of currency 3444 and `moneyCost` 300000.
- The Upgrade button, then Yes on `CONFIRM_UPGRADE_ITEM`, sends `CMSG_CAST_SPELL` 0x3D0175 for spell 1306139
  "Upgrading" with the item as target (Misc 0 0 0, CraftingNPC empty). Effect 0 is 269
  `SPELL_EFFECT_INCREASE_ITEM_BONUS_LIST_GROUP_STEP` with MiscValue 616 (the Champion ItemBonusListGroup).
- `C_ItemUpgrade.UpgradeItem` from addon code is blocked (`ForceTaint_Strong`), so the tests click the real button.

## Checks

- `upgrade.test` (run-test): frame open, item placed, button clicked, server line, client ilvl 295 / rank 2 /
  crests 60. Its last DB lines are `upgrade.check` (`observe check --since-boot`, 6/6 PASS).
- `no-crests.test` (run-test, exit 0): with 0 crests the Upgrade button is disabled, no popup, no cast,
  item stays 292, DB unchanged.
- `staging.test`: level 90, Dornogal, the item, crests, gold.
