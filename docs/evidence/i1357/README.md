# Item 1357: `.bots gear <bot|all> provision [tank|healer|dps] [normal|heroic|mythic|mplus <N>|raid]`

The context word replaces the old quality words. normal = Dungeon_Normal (1), heroic = Dungeon_Heroic (2),
mythic = Dungeon_Mythic (23), mplus N = MythicPlus_End_of_Run (16) with MythicPlusKeystoneLevel N, raid =
Raid_Normal (3). With a context the pool is every item whose bonus tree gives it an upgrade-track list
(ITEM_BONUS_ITEM_BONUS_LIST_GROUP, type 34) for that context. PvP items are dropped by the
ITEM_BONUS_PVP_ITEM_LEVEL_BASE (43) / _INCREMENT (36) bonus in their lists (db2-markers.txt). Each piece is
scored and stored with the lists from `ItemBonusMgr::GetBonusListsForItem`.

Staging: con.sh, parties.sh, create.sh, level.sh (item 1354's scripts, slice renamed to slice-i1357b).

| file | what |
|---|---|
| gear-before.txt | `bots gear all` before provisioning (level 90, starter gear) |
| provision-mythic.txt | `bots gear all provision mythic` output (Qamagea was provisioned once before, alone; the all-pass found it channeling) |
| gear-after.txt | `bots gear all` after that |
| equipped-mythic.tsv | `item_instance` slot/entry/context/bonusListIDs of every Q* bot's equipped item, after `saveall` |
| verify-equipped.py, verify-mythic.txt | the independent read: bonus list -> ItemBonusListGroupEntry group/sequence, ItemScalingConfig item level, PvP bonus, ItemSparse primary stat |
| provision-mythic-second.txt, keep-guard-role-set.txt | the second `provision mythic`: 0 equipped, every slot `worn_kept` (telemetry `Items.gear.role_set`) |
| provision-mplus6-Qatank.txt, equipped-Qatank-mplus6.tsv, verify-Qatank-mplus6.txt | `bots gear Qatank provision mplus 6`: group 617, ilvl 305 |
| give-reference.txt | `bots give Qamagea 239050 1 23` vs the provisioned 239050 on Qaheal: the same bonus lists |
| acceptance.check, acceptance-result.txt | `observe slice-i1357b check` |
| db2-markers.txt | the DB2 rows: Gladiator's/Aspirant's PvP item level lists, group 616/617 lists and their ItemScalingConfig |
