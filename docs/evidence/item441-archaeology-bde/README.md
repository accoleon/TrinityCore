# Item 441 (b,d,e) - archaeology goal fixes (slice arch441b)

## (b) persisted goal on login
Root cause: not reproducible in the current code. LoadBotGoal (BotMgr.cpp) reads CHAR_SEL_CHARACTER_BOT_GOAL, accepts raw <= Archaeology
and stores it; the enum/name/parse mappings all contain Archaeology; nothing else rewrites _botGoals on login. Item 363's 'questing' most
likely came from writing the row while the bot was still in the world (the in-memory _botGoals entry shadows the DB until logout).
Recipe: `.bots logout X` (parks), REPLACE INTO character_bot_goal, `.bots login X` / worldserver restart. Added an INFO line at the apply site.
## (d) Furybot silent after find #1
Root cause: silent early-return gates in UpdateBotImpl. With the gate line added, Furybot logs `tick gated: in combat ... static ticks 254`
(a mob fight lasting minutes held the whole tick); a mounted bot (travel layer mounts it) was gated for ever as well, since nothing dismounted it.
Fix: every gate logs its reason (throttled 30 s); mounted ticks now run and loot/survey dismount first; a 10-tick static POINT move is cleared.
## (e) StopBot race
UpdateBot writes the State back only if the entry still exists (under _stateMutex, nothing slow under it). StopBot logs erase.
## Excerpts (Bots.log)
```
Bot Player-1-00000006 login: persisted goal 'archaeology' applied
Bot Player-1-00000007 login: persisted goal 'archaeology' applied
Bot 'Furybot' archaeology: heading to dig site 27 (nearest of its own, 37 yd away)
Bot 'Furybot' archaeology: survey #1 in site 27 at (392, -3393), cast result 0
Bot 'Furybot' archaeology: tick gated: waiting on a re-survey step (pos 392,-3384, static ticks 0)
Bot 'Furybot' archaeology: survey #2 in site 27 at (397, -3369), cast result 0
Bot 'Furybot' archaeology: find looted (#1), currency 385 0 -> 5
Bot 'Furybot' archaeology: tick gated: waiting on a re-survey step (pos 397,-3312, static ticks 0)
Bot 'Furybot' archaeology: tick gated: in combat (pos 392,-3308, static ticks 125)
Bot 'Furybot' archaeology: tick gated: in combat (pos 392,-3308, static ticks 254)
Bot 'Furybot' archaeology: tick gated: in combat (pos 391,-3308, static ticks 0)
Bot 'Furybot' archaeology: survey #3 in site 27 at (391, -3308), cast result 0
Bot 'Furybot' archaeology: find looted (#2), currency 385 5 -> 10
Bot Player-1-00000007 archaeology: StopBot, State entry erased
Bot Player-1-00000009 login: persisted goal 'questing' applied
```

Skill 794 (character_skills) Furybot: 1 -> 3 after the two finds (saveall, then SELECT).

bot-race-guard:
bot-race-guard: ok (81 container members, 32 allowlisted)
