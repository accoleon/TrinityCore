# Item 427 - Delves C++ port (slice delves427)

Ported: DoomcoreCustom/Delves/{DelveSystem,AtalAmanDelve,ShadowEnclaveDelve,cs_delve}.cpp + DelveData.h (registered in
Custom/custom_script_loader.cpp). Core pieces the scripts need, ported from stefalwow @ 33d5265bc037: Server/Packets/DelvePackets.{h,cpp},
Handlers/DelveHandler.cpp (CMSG_DELVE_TELEPORT_OUT, CMSG_REQUEST_PARTY_ELIGIBILITY_FOR_DELVE_TIERS wired in Opcodes.cpp),
Player::SetDelveData/ClearDelveData, and a Delves-only Scripting/ScriptHelpers.{h,cpp} (SendGossipMessage,
SendShowDelvesCompanionConfigurationUI; the fork's bot/BG helpers there are not ported). cs_delve uses RBAC_PERM_COMMAND_GM: no new permission.

SQL: 2026_10_12_01_world_delves_atal_aman_spawns.sql (verbatim AtalAman_spawns.sql; guids 900308-900740 creature / 900001-900068
gameobject had no collisions in the slice world DB).

LfgDungeons finding: 1515 (Trial of Style), 3025 (Atal'Aman), 3069 (The Shadow Enclave) all EXIST in LFGDungeons.db2 (wowdb2 get LFGDungeons --id N).
The DBErrors lines were a core bug, not missing data: ObjectMgr::LoadGossipMenuAddon tested `addon.LfgDungeonsID && sLFGDungeonsStore.LookupEntry(...)`
(missing `!`), so it logged "non-existing" and zeroed every VALID id. Fixed in C++ (the 4th line, 40277 -> 3069, was the same bug). No SQL needed.

Acceptance (slice DBErrors.log after boot):
- grep -c per 15 script names = 0 each; `referenced by the database, but does not exist` total = 5 (2 perks + 3 unrelated spells, expected)
- grep -c LfgDungeonsID DBErrors.log = 0
- `bots teleport Furybot 5121 -5861 217 2962` ->
  instance_atal_aman_delve: player Furybot entered map 2962 instance 1 difficulty 208 (4 creature spawns, 2 gameobject spawns loaded)   (first grid)
  ... (433 creature spawns, 20 gameobject spawns loaded)   (later, grids streamed)
  updates row: 2026_10_12_01_world_delves_atal_aman_spawns.sql; creature map 2962 = 433, gameobject map 2962 = 68
