# Item 363 - BotGoal::Archaeology (slice-arch363)

Bot Furybot (guid 7, map 0, no client). Skill 794 inserted into character_skills (value 75) while parked; sites
seeded by the core on login (36 rows). `.bots goal Furybot archaeology`. Nearest own site on map 0: 221
(1780 yd away), walked there by the goal itself (MovePoint), no teleport.

Dug fragments (currency 393, fossil): 0 -> 9 -> 16 -> 22 over 3 finds, 4 surveys (site 221).
GRANTED by SQL (parked bot): +25 -> 47, only so the 45-fragment solve could fire inside the time cap.
Solve: project 97 (spell 88930) cast by the goal; character_research_history gained (97, completionCount 1);
character_research_project 97 -> 277.

Not built: cross-map travel (goal only picks sites on the bot's current map; logs it).
Find point is read via Player::GetResearchSiteFindLocation (server-side knowledge, not tool-facing).

## Log excerpt (Bots.log)
```
Bot 'Furybot' goal set to 'archaeology'
Bot 'Furybot' archaeology: heading to dig site 221 (nearest of its own, 1780 yd away)
Bot 'Furybot' archaeology: survey #1 in site 221 at (1916, -4274), cast result 0
Bot 'Furybot' archaeology: survey #2 in site 221 at (2103, -4265), cast result 0
Bot 'Furybot' archaeology: find looted (#1), currency 393 0 -> 9
Bot 'Furybot' archaeology: survey #3 in site 221 at (1999, -4246), cast result 0
Bot 'Furybot' archaeology: find looted (#2), currency 393 9 -> 16
Bot 'Furybot' archaeology: survey #4 in site 221 at (2065, -4103), cast result 0
Bot 'Furybot' archaeology: find looted (#3), currency 393 16 -> 22
Bot 'Furybot' archaeology: solving project 97 (spell 88930), fragments 393 47 -> cast result 0
Bot 'Furybot' archaeology: heading to dig site 221 (nearest of its own, 112 yd away)
Bot 'Furybot' archaeology: survey #1 in site 221 at (2102, -4154), cast result 0
```
