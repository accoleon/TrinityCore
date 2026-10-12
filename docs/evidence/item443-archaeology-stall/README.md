# Item 443 - archaeology post-arrival stall (slice arch443) - INCOMPLETE, no C++ change

Branch base 6b525f5c38. No fix landed: the stall was not reproduced as a code stall, and the cause of the final map-0 jump is open.

## Runs (Furybot, lvl 34 warrior, skill 794 inserted while parked, goal `bots goal Furybot archaeology`)
A. Teleported (DB position while parked) near site 439 on map 571: 2 finds (currency 399 0 -> 8 -> 17), then site 407 re-seeded:
   survey #1..#5 in site 407, finds #3,#4 (currency 399 17 -> 23 -> 32 -> 40 -> 49), solve project 262 cast result 0.
   => post-arrival dig loop on map 571 works; 6 finds in one boot with in-code gates only ("waiting on a re-survey step", "in combat" cleared in <60 s).
   The site-407 area (-84,-4999, z~311) is a Vrykul graveyard: Furybot (hp 8768) DIED 3x there (Blood Shade / Risen Vrykul Ancestor lvl 30,
   `DIED: killer ...`, `resurrected at full health (map 571 ...)`), i.e. the long "in combat" is real fights with a mob-dense site, not a stuck flag.
B. True cross-map run (Menethil map 0 -> boat -> map 571, bots log):
```
Bot 'Furybot' cross-map travel: arrived on map 571
Bot 'Furybot' archaeology: arrived on map 571 for site 407; resuming the dig loop
Bot 'Furybot' archaeology: survey #1 in site 407 at (13, -5091), cast result 0
Bot 'Furybot' archaeology: tick gated: waiting on a re-survey step (pos 44,-5041, static ticks 0)
Bot 'Furybot' archaeology: tick gated: in combat (pos 915,-5494, static ticks 0)   <- ~900 yd from the site, fighting 'Dragonflayer Hunting Hound'
Bot 'Furybot' archaeology: tick gated: in combat (pos -55,-5109, static ticks 0)
Bot 'Furybot' archaeology: no site on map 0; choosing own site 407 on map 571 (-84,-4999), estimated 446 s
```
   The bot was on MAP 0 again by the last line (characters row: map 0 -3661,-458), with no DIED / relog / `Logging in bot` line in Bots.log and
   no "left (player)" in Server.log in that window. Nothing in the archaeology code moves a bot between maps; what returned it to map 0 was not identified.
   0 finds on this run before the bot left map 571.

## Findings
* Archaeology tick: the gates behave (each logged, none sticks); the re-survey step walks 25 yd steps and clears.
* The 900-yd pull is combat movement (bot rotation chasing a mob, e.g. Dragonflayer Hunting Hound), not archaeology movement (WalkTo is only issued out of combat).
* Server.log shows missing Northrend mmap tiles (`Could not load MMAP name:Northrend, id:571, x:33, y:43 ... result: 2`, also x:34,y:41..43)
  near the site: pathing there falls back to straight-line moves, which fits wandering onto bad terrain; unverified.
* Not exercised: death/graveyard path of the map-0 return (suspect: a spirit-release or guide route-travel re-plan; check `BotQuestMgr` state of the
  guide route (Legion Intro is on map 0, "resumed guide ... travelling there first" fires on login when the bot is on 571) racing the cross-map plan).
  Next step: run B with `bots goal` set BEFORE any guide resume (or the guide cleared), and log the map change source.

# Run 2 (slice arch443 @ e07563e667, 2026-10-11 16:08-16:37 PDT) - map-0 cause found and fixed; acceptance NOT met

## Cause of the map-0 return: the bot never left the boat
`BotQuestMgr::TravelToMap` returned `Arrived` the moment `bot->GetMapId() == dest` and cleared the transit plan. The
Menethil -> Valgarde ship changes map mid-sea (~5300 yd before the landing pier), carrying its passengers, so the plan
was dropped before its landing step (`LeaveTransit`) ran: the bot stayed the ship's passenger, walked off on land (a
passenger is only relocated while the transport moves), and on the ship's next departure it was snapped back aboard
(run 1's "in combat (pos 915,-5494)" is on the ship's lane) and carried to map 0 (run 1's -3661,-459 is the Menethil
approach). No death, guide or graveyard path was involved.

Instrumentation (`Player::TeleportTo`, bot sessions, map changes only) - run 2's line at the ship's map switch:
```
Bot 'Furybot' MAP CHANGE 0 (-3370,-329,0) -> 571 (-19,-4,0) options 0x2 spell 0 alive true transport Transport-0-0000000000000000 casting 0 callers [0x189b029 0x189952e 0x1899372 0x1a841bf 0x1aa4ddf 0x1aa4967 0xe1224]
Bot 'Furybot' cross-map travel: on map 571 but still aboard Transport-0-0000000000000000; riding on to the landing pier
```
(options 0x2 = TELE_TO_NOT_LEAVE_TRANSPORT: the transport's own passenger teleport; the "still aboard" line is the new
branch, i.e. exactly the point where the old code declared the arrival.)

Fix: `TravelToMap` keeps running the transit plan while the bot is aboard / `TransitBoarded`, and declares the arrival
only after the plan stepped it off:
```
Bot 'Furybot' step 0 riding 'Ship, Icebreaker (Northspear)' towards dock 36 (104 yd from the landing pier, bot on map 571)
Bot 'Furybot' step 0 stepped off 'Ship, Icebreaker (Northspear)' at (590, -5124) map 571
Bot 'Furybot' cross-map travel: arrived on map 571
Bot 'Furybot' archaeology: arrived on map 571 for site 407; resuming the dig loop
Bot 'Furybot' archaeology: heading to dig site 407 (nearest of its own, 686 yd away)
```
No further MAP CHANGE line for Furybot after the landing (bot stayed on 571 to the end of the window).

## Leave hostile site (new, not exercised: no death at a site in run 2)
`BotArchaeologyMgr::LeaveHostileSite`: after `Bot.Archaeology.SiteLeaveDeaths` (default 2) deaths counted by
`OnBotResurrected` (called from the BotAI corpse recovery) or `Bot.Archaeology.SiteLeaveCombatMinutes` (default 5) of
in-combat ticks at the current site, the site is skipped for `Bot.Archaeology.SiteBlacklistMinutes` (default 30) by both
the on-map and the cross-map site pick; logs "leaving site X after N death(s) and S s in combat there; skipping it for M
min" and "death #N at dig site X". 0 disables each rule. Keys are read quietly; their comment blocks were added to the
slice's `configs/bots.d/bots.conf` (the root reference `configs/bots.d/bots.conf` needs the same three blocks).

## Acceptance not met: 0 finds - new stall below the site cliff
Setup: Furybot logged out, `character_bot_route` row deleted (guide cleared), placed at Menethil (0, -3792,-831), site 439
progress reset to 0 (second 571 site), goal 6 (archaeology). Before: skill 794 = 12/75, currency 399 = 4.
After ~11 min on 571 (saveall): map 571 (42.1,-5184.0,z 3.97), skill 794 = 12/75, currency 399 = 4, site 407 progress 0.
The bot sits on the shore below the site plateau (site 407 is at z~311) and the tick logs nothing after "heading to dig
site 407": step 4 re-issues `WalkTo` every tick with no log, and the stuck detector only fires for a POINT move that does
not move the bot. Likely the missing Northrend mmap tiles (run 1: 571 x33-34 y41-43) making the walk a straight line into
the cliff. Next: log the walk (target, distance, generator) in step 4 and add an "unreachable site" give-up that feeds the
same blacklist; check the 571 mmaps.

Raw window: `stacks/evidence-archive-2026-10-11/docs/evidence/item443-archaeology-stall/run2-furybot-bots.log`
(md5 60f64f0bcaa569988566d40a5338f5b8, see RAW-WINDOWS.md there). bot-race-guard: ok (81 container members, 32 allowlisted).

# Run 3 (slice arch443b @ 8321d249b0, 2026-10-11 17:1x-17:35 PDT) - unreachable give-up; acceptance met (4 finds on 571)

## Code
`BotArchaeologyMgr` step 4 (travel to the site): logs the walk once per new target and then every 20 s (target, 2D distance,
best distance, position incl. z, a fresh `PathGenerator` result: found/FAILED, type bits, point count, seconds without progress).
If the 2D distance to the site has not shrunk by 10 yd for `Bot.Archaeology.SiteUnreachableSeconds` (default 120) the site is
blacklisted through `SiteBlacklistUntilMs` (`Bot.Archaeology.SiteBlacklistMinutes`, same as `LeaveHostileSite`) and the next
tick picks another site. New option, read quietly (default 120, 0 disables). The slice `configs/bots.d/bots.conf` carries the
comment blocks of all four `Bot.Archaeology.*` keys (run 2's three were never committed to a conf; the root conf gets them at promote):

```
# Archaeology dig-site give-up rules (item 443)

#
#    Bot.Archaeology.SiteLeaveDeaths
#        Description: Deaths at the current dig site (counted when the bot is resurrected) after
#                     which the bot leaves the site and skips it for
#                     Bot.Archaeology.SiteBlacklistMinutes. 0 disables the rule.
#        Default:     2

Bot.Archaeology.SiteLeaveDeaths = 2

#
#    Bot.Archaeology.SiteLeaveCombatMinutes
#        Description: Minutes of in-combat archaeology ticks at the current dig site after which
#                     the bot leaves it and skips it for Bot.Archaeology.SiteBlacklistMinutes.
#                     0 disables the rule.
#        Default:     5

Bot.Archaeology.SiteLeaveCombatMinutes = 5

#
#    Bot.Archaeology.SiteBlacklistMinutes
#        Description: How long a dig site the bot gave up (hostile: SiteLeaveDeaths /
#                     SiteLeaveCombatMinutes, or unreachable: SiteUnreachableSeconds) is skipped by
#                     the on-map and the cross-map site pick. 0 = the site is not skipped at all.
#        Default:     30

Bot.Archaeology.SiteBlacklistMinutes = 30

#
#    Bot.Archaeology.SiteUnreachableSeconds
#        Description: A walk to a dig site that has not closed 10 yards on it for this many
#                     seconds (e.g. the site sits on a plateau the walk cannot climb, or the
#                     navmesh tiles are missing) is given up: the site is logged "unreachable" and
#                     skipped for Bot.Archaeology.SiteBlacklistMinutes, and the next tick picks
#                     another site (on this map or across maps). 0 disables the rule.
#        Default:     120

Bot.Archaeology.SiteUnreachableSeconds = 120
```

## Setup and result
Furybot (guid 7) logged out, `character_bot_route` row deleted, skill 794 inserted at 12/75 (no row existed), all other
`character_research_site` rows set to progress 99 (so map 0 sites are exhausted) and 407 + 439 inserted at progress 0, placed
at Menethil (0, -3792,-831), goal archaeology, login. Before: skill 794 = 12, currency 399 = none (0).
After (`saveall`, DB): map 571 (2767,-2484), skill 794 = 16/75, currency 399 = 28.

Walk to 407 (Bots.log, verbatim):
```
Bot 'Furybot' step 0 stepped off 'Ship, Icebreaker (Northspear)' at (591, -5124) map 571
Bot 'Furybot' archaeology: heading to dig site 407 (nearest of its own, 687 yd away)
Bot 'Furybot' archaeology: walking to site 407 target (-84,-4999) 687 yd away (best 687), pos (591,-5124,z 0), path found type 0x24 points 74, no progress for 0 s
Bot 'Furybot' archaeology: walking to site 407 target (-84,-4999) 282 yd away (best 282), pos (173,-5116,z 0), path found type 0x4 points 39, no progress for 0 s
Bot 'Furybot' archaeology: walking to site 407 target (-84,-4999) 224 yd away (best 226), pos (42,-5184,z 4), path found type 0x4 points 2, no progress for 21 s
Bot 'Furybot' archaeology: walking to site 407 target (-84,-4999) 224 yd away (best 226), pos (42,-5184,z 4), path found type 0x4 points 2, no progress for 101 s
Bot 'Furybot' archaeology: site 407 unreachable (closest 226 yd, now 223 yd, no 10 yd of progress in 120 s at pos (43,-5183,z 3)); skipping it for 30 min
Bot 'Furybot' archaeology: heading to dig site 439 (nearest of its own, 3827 yd away)
```
PathGenerator type bits: 0x4 = PATHFIND_INCOMPLETE (a partial path ending at the shore, 2 points), 0x24 = INCOMPLETE|SHORT
while still far away. So the generator itself reports a partial path at the foot of the cliff; the walk then idles there.
The give-up moved the bot to site 439 (2889,-2624, same map, 3827 yd) on foot; finds on map 571:
```
Bot 'Furybot' archaeology: find looted (#1), currency 399 0 -> 8
Bot 'Furybot' archaeology: find looted (#2), currency 399 8 -> 16
Bot 'Furybot' archaeology: find looted (#3), currency 399 16 -> 21
Bot 'Furybot' archaeology: find looted (#4), currency 399 21 -> 28
```
4 finds >= 2 in one boot; skill 794 12 -> 16, currency 399 0 -> 28.

## mmaps (map 571, `data/mmaps`, not regenerated)
Naming is `0571_XX_YY.mmtile` (underscores). 436 tiles, X = 07..33. Tiles under the shore and the site exist and are not empty:
`0571_32_41.mmtile` 1300536 B, `0571_32_42` 686712, `0571_33_41` 46044, `0571_33_42` 3664, `0571_33_40` 85808 (the site (-84,-4999)
and the stall point (42,-5184) both fall in tile 32/41). Absent: `0571_33_43` and every `0571_34_*`/X>33 (the data stops at X=33), which is
the only "Could not load MMAP name:Northrend, id:571, x:33, y:43 ... result: 2" in this boot (result 2 = file not found, not a version error).
So the stall is not a missing tile under the site: the mesh holds, but gives an INCOMPLETE path - the plateau is not connected to the
shore in the navmesh (the cliff, z 4 -> ~311), and run 1's x:34 tiles are only the mesh edge.

## Not exercised
`SiteLeaveDeaths` / `SiteLeaveCombatMinutes` (no death at a site this run). Site 407 stays blacklisted 30 min; it was not retried.
Raw window: `stacks/evidence-archive-2026-10-11/docs/evidence/item443-archaeology-stall/run3-furybot-bots.log` (md5 a53024023caea51c0e7a92609c970fec, RAW-WINDOWS.md there).
