# Devourer Void Ray, Collapsing Star and The Hunt against Zalam (Qd8PDF6ZC7MtLWXG#22), slice i1716d

Two raid finder Nek'zali kills, one build (60cf110add): pull 1 = nekzali-ch.stage (Zalamch, 192.9 s), pull 2 =
nekzali-ci.stage (Zalamci, 203.4 s), both in the 192.0-240.0 s band. nekzali-cf/cg were staged on 30b982cd56, which
crashed on the first Collapsing Star (SpellScript::IsHitCrit assert in an effect hook); those bots never reached the boss.
Slice bots.conf: Bot.Raid.Enabled = 1, Bot.Debug.CombatMetrics = 1, Bot.Debug.SpellHits = 1, Bot.Stage.SkipFinderItemLevel = 1.

Files: pullN-ref-players.{txt,json} (`telemetry i1716d encounter N --ref Qd8PDF6ZC7MtLWXG#22 --players --stage
measure.stage --wcl`), abilities-after.txt / abilities-remeasure2.txt (`devourer_abilities.py <bots-events.sqlite>`, the
per-channel and per-charge view), void-ray-rows.txt (encounter_spell rows of 473728, 1213649, 1214595).

Void Ray "729 casts": the telemetry counts each tick spell (1213649, 1214595, cast by spell_dh_void_ray's periodic
script) as a cast; the reference counts the channel 473728. Channels per kill are 15-18 against 20. Per channel (all tick
damage / 473728 casts): remeasure2 0.50-0.65 of Zalam, now 0.64 / 0.64.
