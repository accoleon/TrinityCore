# Item 461 probe run 2: why the 12.1 client drops the club finder description

Verdict: NOT FIXED. No FeatureSystemStatus field tried fixes it; description still 0 bytes. Server code unchanged
(tree == ba48abf417 + this evidence). See run 1: docs/evidence/clubfinder461/EVIDENCE.md.

## Probe table
| probe | result |
|---|---|
| /dump C_SocialRestrictions.IsChatDisabled(), IsMuted(), IsSquelched(), CanReceiveChat() (baseline, bot-less char) | false, false, false, true -> no social restriction visible to Lua |
| /dump C_ClubFinder.IsEnabled(), IsCommunityFinderEnabled(), Kiosk.IsEnabled() | true, true, false (client has the finder enabled) |
| baseline route (guild created in-session, J, chat tab -> Recruitment -> tick -> type --raw -> Accept) | POSTCLUB hook receives text (print "POSTCLUB 7 1 0 TestRecruits Item461 recruit message ..."); DB `club_finder_posting.description` EMPTY (postingId 1, flags 2101280, lastPoster 2) - same as run 1 |
| IsAccountOptedInToAADC = true (CharacterHandler.cpp after IsChatMuted) | WORSE: client then reports "You can't send or receive messages while chat is disabled." (guild Chat tab greyed with tooltip "...while chat is disabled", Recruitment button unreachable). Reverted. Note: after the rebuild even IsChatDisabled-like state did not need AADC prompt. So AADC bit=true => chat disabled; the opposite direction (false, already the default) is what baseline has. |
| GlobalUserGeneratedContentMuteEnabled / AccountUserGeneratedContentIsRisky pair | NOT tried: defaults (false) already mean "unrestricted"; setting true can only restrict more, and the AADC result shows these bits do change client chat gating. Time cap. |

Side finding: a post made after relog could not be reproduced with AADC on (Recruitment button lives on the guild Chat tab, which is disabled then).

## New lead (not tested)
Unhandled client opcodes at login: CMSG_FETCH_BLEEP_PROXIES (0x4301A1), CMSG_REFRESH_BLEEP_TOKENS (0x4301A2),
CMSG_EXPIRE_BLEEP_TOKENS (0x4301A3), CMSG_BLEEP_PONG (0x4301A0), CMSG_SET_EXCLUDED_CHAT_CENSOR_SOURCES (0x430133);
all STATUS_UNHANDLED (Opcodes.cpp:249,462,464,947,1042). Replies SMSG_FETCH_BLEEP_PROXIES_RESPONSE (0x450383),
SMSG_REFRESH_BLEEP_TOKENS_RESPONSE (0x450384), SMSG_BLEEP_PING (0x4C000C) are STATUS_UNHANDLED too; BleepToken struct in
AuthenticationPackets.h:260, glue `UseBleep` NYI at SystemPackets.h:239. The 12.x client plausibly strips free text
that has no server-issued bleep (text moderation) token. Next probe: answer CMSG_FETCH_BLEEP_PROXIES /
CMSG_REFRESH_BLEEP_TOKENS with an empty-but-valid response and re-run the route; capture their payloads first
(Logger.network=2 line shows them as "not handled opcode"; add a hex dump).

## Recipe notes
- Logger.network=2 must be added to the slice configs/worldserver.conf or the `desc N bytes` debug line never prints
  (this run: appended `Logger.network=2,Console Server`; the line was not re-observed because run ended before the post
  path was reachable after the AADC probe; baseline DB row shows description empty, run 1 logged "desc 0 bytes").
- Recruitment button is on the guild Chat tab (793,157), only present while the chat tab is enabled; on the roster tab
  there is none. list-pick Amelia selected the bot-controlled char Amelia (guild leader via `.guild create Amelia "TestRecruits"`,
  name needs quotes).
- Slash commands: key Return, type --raw, key Return; an Escape before it clears leaked chat text.
- ASSERT/Crash count 0.
