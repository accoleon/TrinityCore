# Item 456: club finder post acceptance (slice clubfinder456)

Fix: `SendFeatureSystemStatus()` (CharacterHandler.cpp) now sets `ClubFinderEnabled = true`. `CharacterCommunitiesEnabled` left false: the Guild Finder sidebar entry and the Recruitment button appeared without it (screenshot j1). The glue-screen packet has no ClubFinder flag.
Port: Guild.cpp includes ClubFinderMgr.h; `Guild::Disband()` calls `RemovePostingForClub(m_id)`; `Guild::SetName()` updates the posting name (GetPostingForClub/SavePosting). HandleSetInfo auto-post NOT ported.
Route: real UI clicks (J -> Recruitment -> tick "List My Guild in Guild Finder" -> Accept), no /run Lua. `Logger.network=2` in the slice conf. Note: the typed description did not land (description column empty); not needed for the proof.

## Server.log
    CMSG_CLUB_FINDER_POST [[Player: Chana Player-1-00000001, Account: 1]] for club 1 ("TestRecruits")
    ClubFinder: [Player: Chana Player-1-00000001, Account: 1] posted guild 1 as posting 1 ("TestRecruits").
    CMSG_CLUB_FINDER_REQUEST_CLUBS_DATA [...]: PostingIds: 1, Type: 1, LinkedLookup: false
    SMSG_CLUB_FINDER_LOOKUP_CLUB_POSTINGS_LIST [...]: 1 record(s)

## DB after `saveall`
    postingId 1 | clubId 1 | name TestRecruits | recruitmentFlags 2101280 | type 1 | lastPosterGuid 1 | lastUpdatedTime 1791861204

## Hooks (console; the typed `.guild rename` in the client without quotes was not parsed)
    guild rename "TestRecruits" "Renamed456"  -> club_finder_posting.name = Renamed456, guild.name = Renamed456
    guild delete "Renamed456"                 -> club_finder_posting count 0, guild count 0

## Crashes
    observe logs --grep 'ASSERT|Crash' --match count -> 0 ASSERT / 0 Crash
