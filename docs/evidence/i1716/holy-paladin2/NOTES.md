Holy Paladin raid healing, raid finder Nek'zali the Soulcoiler (3470), slice i1716hp2 (branch slice/i1716hp2).

Fix (commit 65cf2ecf4a): contrib/bots/rotations/native/65_holy.dsl raid rows + migration
sql/updates/characters/master/2026_12_14_29_characters_bot_rotation_holy_paladin_raid_heal.sql; spell_pal_divine_toll
(src/server/scripts/Spells/spell_paladin.cpp) sends Holy's Holy Shocks to injured allies first, most injured first.

Causes read from remeasure 7 (slice/i1716m8 commit 9879e531ce) and the reference players (ref-raw-by-ability.txt):
- Light of Dawn 85222 heals up to 5 injured allies within 40 yd (DB2 effect 0 radius 40); the raid row asked 4 members
  below 80 percent within 15 yd, so Nahivleln cast 3 Light of Dawn against the Qd8PDF6ZC7MtLWXG#22 player's 20.
- Holy Shock heal rows banded on projected health < 90, so in a 7-healer raid most Holy Shocks went to the boss
  (remeasure 7 c-x-a: 30 damage hits, 18 heal hits; the reference player: 115 heal hits, Holy Shock raw 52.0 k/s).
- Divine Toll waited for 3 members below 90 percent (first cast 38 s into the pull; the reference casts at 5.4 s and
  every 30-36 s) and its script put enemies ahead of allies, so its five Holy Shocks hit adds and the boss.
- No raid filler spent mana: every Holy Paladin ended at 89-100 percent mana; the Qd8 reference spends to 46 percent
  (Holy Light 6 casts, 16.3 k/s raw).

Staging: slice bots.conf Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1, Bot.Rotation.Debug = 1 (rotation
lines and idle reasons). Wave 1 = wave1.stage (cx + cx-s + p + p-u from remeasure 7), 832 lines ok; parked with
`bots logout` (100 names); wave 2 = cx.stage --suffix m and o, p.stage --suffix n and r (cx-m/cx-o/p-n/p-r.stage).
Encounters: 1 cx-s, 2 cx, 3 p-u, 4 p, 5 cx-m (1 death, Lelkraelcxm Warrior-Arms), 6 p-n, 7 p-r, 8 cx-o (kills.check).

Files: summary.txt (hpsum.py: per bot raw/effective ratio, casts per minute ours/reference, Light of Dawn hits per
cast, active time, mana at the end of the pull; per copy the spec-sum raw ratio; the median), w1-/w2-summary.txt (per
wave), <wave>-<copy>-ref-players.{txt,json} (telemetry encounter --ref --players --stage), <wave>-<copy>-rawheal.json
(rawheal.py), <wave>-rotation-lines.txt (idle.py: rotation casts per DSL line, not_cast gates, idle reasons),
w1-ours-raw-by-ability.txt (ourraw.py), ref-raw-by-ability.txt (refraw.py, Warcraft Logs healing table per player).

Open: the Lightsmith bot (Vlishougels, reference Paladin-Holy 1 of YrXcwT3CxzbGtPQg#1) is 0.58-0.82 per bot, active
51-66 percent: its idle reasons are no_rule_matched (5 Holy Power, nobody below the Word of Glory band, victim beyond
melee for Shield of the Righteous) and Judgment / Holy Shock out_of_range on the boss from the healer band
(w*-rotation-lines.txt), while its reference stands in melee. The Herald bot on that roster (Getelsith) is 1.06-1.43
per bot against a reference that casts Holy Shock 6.9 times per minute; the copy sums are in band.
