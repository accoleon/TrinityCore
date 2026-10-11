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
