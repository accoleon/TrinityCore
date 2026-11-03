# item 855 rev 5: bots learn only through TrinityCore; Windwalker ladder without repeat-cast gates

Slice i855, build 974c767387. Fresh bots after deleting all 16 roster bots: Rex (warrior, guid 9),
Wayne (paladin, 10) from the pool; Sten (monk, 11), Elenore (priest, 12) from `.bots create random`;
all raised to 10 with `.character level`. Check file: `acceptance-rev5.check` (8/8 PASS).

## Spell grants removed
`learned (derived )?rotation spell` / `learns its class resurrection`: 0 in every window.
Sten `character_spell` holds only 376777; the talent-spell query (8 ids) returns no row. Its
purchased Windwalker trait entry: config 1793680535 node 101143 entry 124933 rank 1 (spell 115175).
`.bots knows` (Player::HasSpell) at level 10 - known: 100780 100784 107428 101546 322109 115546
117952; not known: 113656 392983 152175 388193 443028 461404 1249625.

## Taunt / resurrection from TrinityCore alone (SkillLineAbility, SpellLevels)
| class | spell | SLA row | AcquireMethod | level | HasSpell at 10 |
|---|---|---|---|---|---|
| warrior | Taunt 355 | 35968 | 2 AutomaticCharLevel | 8 | 1 (Rex) |
| paladin | Hand of Reckoning 62124 | 35967 | 2 | 9 | 1 (Wayne) |
| death knight | Dark Command 56222 | 35969 | 2 | 9 | - |
| druid | Growl 6795 | 35970 | 2 | 9 | - |
| monk | Provoke 115546 | 35971 | 2 | 9 | 1 (Sten) |
| demon hunter | Torment 185245 | 43512 | 2 | 9 | - |
| priest | Resurrection 2006 | 35882 | 4 LearnedOrAutomaticCharLevel, flags 0x80 | 10 | 1 (Elenore) |
| paladin | Redemption 7328 | 35887 | 2 | 13 | 0 at 10 (Wayne) |
| shaman | Ancestral Spirit 2008 | 35885 | 2 | 13 | - |
| druid | Revive 50769 | 35883 | 2 | 13 | - |
| monk | Resuscitate 115178 | 35886 | 2 | 13 | 0 at 10 (Sten) |
| evoker | Return 361227 | 46324 | 4 | 12 | - |
| death knight | Raise Ally 61999 (battle res) | 25608 | 2 | 19 | - |
`Player::LearnSkillRewardedSpells` learns rows with AcquireMethod 1/2 (and 4 when the spell's
ShowFutureSpellPlayerConditionID and SLA conditions pass) once max(SpellLevel, BaseLevel) <= level.

## Rotation (Sten, Bots.log, both windows)
| spell | verified casts | verification FAILED |
|---|---|---|
| Tiger Palm 100780 | 25 | 44 (17 target dead) |
| Blackout Kick 100784 | 1 | 13 (5 target dead) |
| Crackling Jade Lightning 117952 | 0 | 0 |
| Spinning Crane Kick 101546 | 4 | - |
| Rising Sun Kick 107428 | 0 | 0 (rung never chosen) |
Quote: `DEBUGBot 'Sten' rotation cast verified: spell 100784 landed on 'Riverpaw Outrunner' (hp 2422 -> 1368)`.

## Quest 45
`character_queststatus_rewarded` guid 11 quest 45 present; event
`2026-11-03 04:40:40|Guide.quest.turned_in|{"step":114,"quest":45,"quest_level":10,"to":"gameobject","entry":56,"xp":700,"reward_item":0}`
(staged 04:40:29 UTC).

## Retreat (3+ enemies)
Floor 99 window: four retreats with 3-4 attackers; no 101546 or cast-time ladder cast between
`retreats from the fight` and `retreat END`; one `retreat: interrupting spell 1231418` (Recuperate
channel started by the recovery path). Floor 20 window, Bots.log lines 37-77:
```
INFO Bot 'Sten' retreats from the fight at guide step 151 (kill): health 73.0% (floor 20%), time to die 18.3 s vs time to kill 23.1 s (losing), 9 attacker(s) - Murloc Forager ...
INFO Bot 'Sten' [native] rotation spell 101546 not cast: the pack retreat is active and the spell is channelled or has a cast time; site BotRotationMgr.cpp:6005
INFO Bot 'Sten' retreat END at (-9149.2, -1128.8, 72.1), in combat 1, hp 10.6%
```

## Pool refill
Deleted 04:32:19-04:32:38 UTC; `character_bot_roster` stayed 0 through 04:35:11 (no creation line
in 150 s): the pool creates only at startup (`BotPoolMgr.cpp:205` "the missing bots are created at
the next startup"). On the restart: `Bot pool roster filled in 254 ms: created 2 bot(s)` (Min = 2).
Live has Bot.AutoLogin.Min = 13: the live plan needs a worldserver restart after the deletion.
