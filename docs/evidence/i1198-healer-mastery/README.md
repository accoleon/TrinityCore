# i1198 healer mastery (PR #32162) Flash of Light measurement

Bot.Debug.SpellHits writes `Combat.metrics.spellhit` rows to the bot event log (logs/worldserver/bots-events.sqlite,
table `event`), not to Bots.log; `spellhit-rows.tsv` is those rows (event id = line id), Flash of Light 19750 on Twartwo.
Caster Hpalone (Holy Paladin, 183997 effect 0 = 25.5, 197446 effect 0 = 30) at map 0 (-8914.6, -133.9, 80.54).
Non-crit means: case1 coord 8 (d=5) 5176.53 n19; case2 coord 28 (d=25) 4640.75 n20; case3 coord 40 (d=37) 4248.00 n24;
case5 base (183997 removed, d=5) 4118.74 n23; case4a beacon on Cwarone, T coord 35 (d=32) 5142.24 n17;
case4b same, 197446 removed 4371.94 n17.
