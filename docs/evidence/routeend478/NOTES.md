# item 478: route-end re-selection
Change: BotQuestMgr.cpp end-of-route branch (after GetNextRoute finds none) calls SelectRoute(bot, &state.FinishedRoutes);
new State::FinishedRoutes (session-only) is the exclusion; SelectRoute/SelectRouteInternal take an optional exclude vector.
Bounded by RouteTransitions < MAX_ROUTE_TRANSITIONS. No candidate -> logs "...no other guide fits it...; parking" then Finished=true as before.
Relog path: ResumeRouteCursor at N/N reaches the same end branch, so no second mechanism (verified: Furybot below).
Bots: the slice DB (cloned from live) already had Furybot (L34) on Legion Intro 159 and Trailbot (L30) on a 21/21 guide in character_bot_route; just booted.
Parking fallback not exercised live (needs a bot with zero other candidates); reasoned from code: SelectRoute returns nullptr -> falls through to the unchanged park.
Observed: Trailbot chained through several guides, stopping at the transition cap.
## Log lines
Bot 'Trailbot' resumed guide route 'Leveling Guides\Battle for Azeroth (10-70)\Kul Tiras\Mechagon Island\Blueprints\Blueprint: Hundred-Fathom Lure' at step 21/21
Bot 'Furybot' resumed guide route 'Leveling Guides\Legion (10-70)\Legion Intro' at step 159/159
Bot 'Furybot' (level 34) selects guide 'Leveling Guides\Dragonflight (10-70)\Primal Storms Questline' on map 0 (48 steps): its content starts at level 10, the guide's own label band is 10-70; 11 candidate(s) skipped for content above the bot, 20 for recorded bot deaths, first 'Leveling Guides\Cataclysm (10-70)\Mount Hyjal (30-70
Bot 'Furybot' finished guide 'Leveling Guides\Legion (10-70)\Legion Intro' with no successor; re-selected 'Leveling Guides\Dragonflight (10-70)\Primal Storms Questline' (48 steps)
Bot 'Trailbot' (level 30) selects guide 'Leveling Guides\Draenor (10-70)\Garrisons\Followers\Follower Apprentice Artificer Andren' on map 4294967295 (36 steps): its content starts at level 10, the guide's own label band is 10-70; 85 candidate(s) skipped for content above the bot, 40 for recorded bot deaths, first 'Leveling Guide
Bot 'Trailbot' finished guide 'Leveling Guides\Battle for Azeroth (10-70)\Kul Tiras\Mechagon Island\Blueprints\Blueprint: Hundred-Fathom Lure' with no successor; re-selected 'Leveling Guides\Draenor (10-70)\Garrisons\Followers\Follower Apprentice Artificer Andren' (36 steps)
