# Item 449 - PerksProgram (Trading Post) + ClubFinder port (stefalwow @ 33d5265bc037)

Slice perks449, branch slice/perks449. Raw PNGs: stacks/evidence-archive-2026-10-12/docs/evidence/perks449/ (RAW-WINDOWS.md there).

## Ported
PerksProgramMgr, ClubFinderMgr, PerksProgramPackets, ClubFinderPackets, PerksProgramHandler, ClubFinderHandler,
npc_perks_program_vendor.cpp (go_perks_collectors_cache), opcode registrations (30 handlers/status lines), WorldSession
declarations, CharacterDatabase statements, Player perks load/save/ModifyPerksCurrency + login query holder, World.cpp
manager loads, ObjectGuidFactory::CreateClubFinderPosting, CURRENCY_TRADERS_TENDER, PerksVendorItem::operator!=, and the
DB2 stores the managers need that the slice lacked (GuildTabardEmblem, PerksActivityXInterval, ChatProfanity, with hotfix statements).
Beyond the source: Player::ModifyCurrency syncs the PerksProgramCurrency update field for Trader's Tender, because the
Trading Post UI reads its balance from that field (without it `.modify currency` showed 0 and the client refused the purchase).
Not ported: Guild.cpp club-finder hooks, GuildRenameMgr, ClubStreamHistoryMgr.

## SQL
Tables from the four stefalwow files already exist (migrations 2026_10_09_01_*; all character_perks_*, club_*, guild.flags, perks_* world tables present).
Only missing item: creature 249042 kept ScriptName npc_perks_program_vendor (no creature script exists) -> new migration
2026_10_12_07_world_tradingpost_vendor_scriptname.sql (updates row state RELEASED). `wow-sql-migration check`: verdict ok.

## (a) DBErrors
`grep -c "npc_perks_program_vendor\|go_perks_collectors_cache" logs/worldserver/DBErrors.log` -> 0 after the migration boot (1 before).
## (b) Server.log
Loading Perks Program vendor items... / monthly rotation... / activity intervals... / current activities... / Loading Club Finder data...
ASSERT=0 Crash=0 SIGSEGV=0 (observe logs --match count).
## (c) Purchase (headless client, GM char Chana)
`.npc add 219244` (Andee Seabraid, perks gossip menu 34385), `.modify currency 2032 1000`, right-click NPC, gossip option, Trading Post UI (balance 1000), Archer's Shadow Talon (80) -> Purchase.
Server.log (Logger.network=2 in the slice conf):
    SendPerksProgramVendorList: Sending 6 items, frozenID=0, VendorGuid=Creature-0-1-609-0-219244-0000000223, PlayerGuid=Player-1-00000001
    HandlePerksProgramRequestPurchase: VendorItemID=1322, VendorGuid=Creature-0-1-609-0-219244-0000000223
    DeliverPerksReward: VendorItemID=1322, ... ItemModifiedAppearanceID=304086 ...
    HandlePerksProgramRequestPurchase: DeliverPerksReward done
characters DB after saveall: character_perks_purchases (1,1,1322,1791842788,1); character_perks_currency purchased_count=1;
character_currency (1,2032,920) i.e. 1000 -> 920. Client chat: "[Archer's Shadow Talon] has been added to your appearance collection."
## (d) Club finder post - NOT exercised
`.guild create Chana "TestRecruits"` worked; Guild & Communities (J) opened with Roster/Perks/Info tabs but no Recruitment/Guild Finder
tab or posting entry was reachable in this client build (screens in archive: guild-info-no-recruitment-tab.png), so CMSG_CLUB_FINDER_POST
was never sent. No ClubFinder handler log lines, club_finder_posting = 0 rows. Only the ClubFinderMgr load at boot is proven.
