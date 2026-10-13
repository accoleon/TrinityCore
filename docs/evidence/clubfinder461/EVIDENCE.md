# Item 461: club finder posting description saved empty

Verdict: NOT a typing artifact and NOT a server decode/save defect. The client engine sends the
CMSG_CLUB_FINDER_POST with a 0-length description even though the Recruitment Message box holds the
text and the Blizzard Lua passes it to C_ClubFinder.PostClub. The server stores exactly what arrives.

## Route
Chana (guild leader of `.guild create Chana "TestRecruits"`), J -> Recruitment (click 587,494) -> tick
"List My Guild in Guild Finder" (491,137) -> click into message box (640,320) ->
`./client.sh clubfinder461 type --raw "Item461 recruit message"` -> screenshot (text visible in the box,
r2/v1) -> Accept (564,471). Logger.network=2. Only C++ change: `desc {} bytes` in the HandleClubFinderPost debug line.

## Client side (Lua hook, `/run hooksecurefunc(C_ClubFinder,"PostClub",function(...) print("POSTCLUB",select("#",...),...) end)`)
    POSTCLUB 7 1 0 TestRecruits Item461 recruit message 0 table: 1
=> the description reaches the C API (4th arg).

## Server.log
    CMSG_CLUB_FINDER_POST [[Player: Chana Player-1-00000001, Account: 1]] for club 1 ("TestRecruits", desc 0 bytes)
Raw payload (temporary hex log, since removed; 4-byte opcode first, 47 bytes total):
    4701430018000401000000000000000000000000000000201020000000000000000000546573745265637275697473
Decode: payload bits 18 00 04 = name len 0001100 (12), desc len 12 bits = 0, type 001 = 1, cross 0; then
ClubId=1, specs=0, flags=0x201020, ilvl=0, avatar=0, "TestRecruits" (12 bytes) - all 47 bytes accounted for,
no description bytes anywhere in the packet. ClubFinderPost::Read is correct for this layout (rpos 4 -> 7 after
bits -> 35 after avatar).

## DB (after saveall)
    postingId 1 | name TestRecruits | description (empty) | type 1

## Crashes
    observe logs --grep 'ASSERT|Crash' --match count -> 0 ASSERT / 0 Crash (checked after run 1)

## Left / ideas
The client withholds the description from the wire. Not found: a server-sent flag gating it (SMSG_FEATURE_SYSTEM_STATUS
only carries ClubFinderEnabled here), nor a separate opcode carrying the message (no CMSG_CLUB_FINDER_* for it).
Next probes: other FeatureSystemStatus/glue fields (text moderation / profanity-filter related bits), or the
SMSG_CLUB_FINDER_* responses the client may need before it attaches the text; compare with a retail capture.
Side note: a non-raw `type` of a slash command leaks keys into hotkeys when chat is not open (use key Return, type --raw, key Return).
