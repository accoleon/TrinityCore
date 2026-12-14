Restoration Shaman raw healing against the raid finder reference player (YrXcwT3CxzbGtPQg#1, Shaman-Restoration 1, actor 10, 137.8 k/s raw, 47.0 k/s effective, 66% overheal) on raid finder Nek'zali (3470), slice i1716rs2. Rosters: remeasure6 p.stage / q.stage (Yr#1), each staged into a fresh raid finder raid (Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1), suffixes a, b (after 1) and c, d (final).

Files: ref-casts.txt (refcasts.py: Warcraft Logs Casts table of actor 10), ref-heal.txt (refheal.py: Healing table by ability, pets included), refrain.py (Healing Rain 73921 tick timeline of the player's own events), <side>-ours.txt (ours.py: landed casts = cast_verified + cast_unverified events, per minute beside the reference; heal and absorb rows by spell; damage), <copy>-ref-players.txt / <copy>-wcl.txt (telemetry), <copy>-rawheal.json + healers-raw-wave{1,2}.txt (remeasure6 rawheal.py), kills.check + kills-check-output.txt, closed-kill-lines-wave{1,2}.txt.

| side | build | enc | bot | kill s | players | deaths | raw k/s | raw ratio | eff ratio | damage k/s |
|---|---|---|---|---|---|---|---|---|---|---|
| before | 812d960be8 | 1 | Hahorxp | 150.5 | 25 | 0 | 60.6 | 0.44 | 0.88 | 34.8 |
| before | 812d960be8 | 2 | Hahorxq | 147.6 | 25 | 0 | 66.8 | 0.49 | 0.98 | 34.6 |
| after 1 | cbac7a727d | 5 | Hahorxpa | 139.3 | 25 | 0 | 129.9 | 0.94 | 1.84 | 35.9 |
| after 1 | cbac7a727d | 6 | Hahorxqb | 143.4 | 25 | 0 | 112.4 | 0.82 | 1.50 | 35.2 |
| final | + raid Riptide | 11 | Hahorxpc | 146.2 | 25 | 0 | 168.3 | 1.22 | 2.41 | 26.8 |
| final | + raid Riptide | 12 | Hahorxqd | 144.8 | 25 | 0 | 132.8 | 0.96 | 1.88 | 28.8 |
Reference damage done 9.6 k/s (Lightning Bolt 7.0, Acid Rain 2.6).

Casts per minute (landed), before (enc 1 / 2) -> final (enc 11 / 12), reference:
Lightning Bolt 10.4/10.6 -> 17.2/18.6, ref 6.15; Lava Burst 8.8/9.8 -> 0/0, ref 0; Flame Shock 6.0/5.7 -> 0/0, ref 0; Riptide 4.8/5.3 -> 9.0/7.0, ref 5.0; Chain Heal 2.0/2.0 -> 14.4/8.7, ref 3.46 (plus Lively Totems' free casts, not counted); Healing Stream Totem 3.6/3.3 -> 3.3/3.3, ref 2.31; Surging Totem 1.6/2.0 -> 2.5/2.1, ref 1.92; Stormstream Totem 0.4/0 -> 0.4/0.8, ref 1.15; Healing Wave 1.6/0 -> 0.4/0, ref 1.15; Nature's Swiftness 0/0.4 -> 0.4/0.4, ref 0.38; total 39.1/39.4 -> 48.4/41.4, ref 22.3. Healing Tide, Spirit Link, Ascendance, Unleash Life: the reference casts none; ours 0-1 each.

Causes:
1. Healing Rain (the Surging Totem's) hit 273-348 allies a pull (ref 593 own events, 851 with the totem's) because the bot dropped Surging Totem at its own feet (cast 444995 self), away from the melee. Ref ticks hit 5-6 allies (refrain.py histogram). Fix: in a raid, Surging Totem on cooldown at the tank (cast_at group_tank): 402-564 hits, raw 18-22 -> 27-38 k/s.
2. The bot spent 37 global cooldowns per pull on Flame Shock and Lava Burst (ref 0). Fix: those two only outside a raid (group_members < 10).
3. Heals held while the raid sat at 90-95 percent: Chain Heal needed 3 members at 90 percent, Riptide a member at 85. Fix: in a raid Chain Heal from 3 members at 95 percent, Riptide at 95 percent.
4. Lively Totems 445034 (Restoration): unimplemented free Chain Heal on Healing Stream / Stormstream / Healing Tide / Spirit Link Totem. Swelling Tides 1312843: unimplemented Riptide extension (3000 ms) on Healing Stream / Stormstream Totem. Both implemented in spell_sha_restoration_totem_summon (the bot carries both traits: entries 117479, 140663). Chain Heal hits per rotation cast went from 5.0 (enc 1) to 7.0 (enc 11), the free casts.
5. Earthsurge 455590 (Restoration side): data-driven, no code needed. Its effect 2 is aura 219 (flat modifier by spell label 1677, PointsIndex1) +15 on Earthliving 382024 effect 1 (aura 283, healing received from the caster), which Unit::SpellHealingBonusTaken applies for the caster's spells in class mask [1]=512.
6. Healing Stream / Stormstream Totem +30%: 1267093 is trait rank 2 (entry 136976, curve 98612: 40%) and reaches the totem's heal through WorldObject::GetSpellModOwner (a totem takes its owner's modifiers); class masks match (52042 / 1267745 mask[1]=8192).

Open:
- Composition still differs: Chain Heal 47-70 k/s raw against 12.8, Lightning Bolt 42-45 casts against 16 (damage 2.8-3.0x the reference), Healing Rain 36-38 k/s against 52.3, Stormstream 4-8 against 18.6, Healing Stream Totem 8-10 against 14.3 at a similar hit count (raw per hit 7k against 11.6k; not traced), Earthliving 12-14 against 14.1.
- Our Healing Rain is one area trigger at a time (spell_sha_healing_rain reads GetAreaTrigger(1298679)); the reference timeline shows a second rain overlapping (32-36 s, 105-110 s, 148-155 s), which the Restoration set 2pc proc (spell_sha_restoration_set_2pc) or the Surging Totem's own rain can explain. Not traced.
- The other healers lose raw when the shaman heals more: Holy Paladin Getelsith 0.73/0.69 before -> 0.78/0.41 final.
- Stormstream Totem: 0-2 casts against 3; the grant is 6% per Riptide cast (1267016 effect 0) plus Nature's Swiftness (1267120). With 13 Riptides and 1 Nature's Swiftness the reference's 3 is above the expected 1.8; no DB2 source for more.

## Round 2 (review: drop the 95 percent raid rules, re-measure)

Branch rebased onto bots 69d93958e0. Migrations renumbered past the Restoration Druid slice i1716rd (which holds world 2026_12_14_06 and characters 2026_12_14_11): world 2026_12_14_07_world_resto_shaman_totem_summon.sql, characters 2026_12_14_12_characters_bot_rotation_resto_shaman_raid.sql.

Changes: the raid Chain Heal rule (3 members at 95 percent) and the raid Riptide rule (a member at 95 percent) are gone; Chain Heal and Riptide keep the rules they had before (3 at 90 percent, a member at 85 percent). Kept: Surging Totem at the tank, Flame Shock / Lava Burst only outside a raid, Lively Totems, Swelling Tides. New: the Surging Totem casts its own Healing Rain for the totem's 25 s (the shaman's cast used the 18 s area trigger and the shaman's single Healing Rain aura, which the class set 2pc proc - Healing Wave / Chain Heal, 3 procs a minute, an 8 s rain at the healed ally - refreshed to 8 s and moved); the rain pulses at the totem once its area trigger runs out; 73921 skips totems as targets. The shaman wears 3 Ophidian Oracle pieces (head, shoulder, hands: ItemSetSpell 7734, 2pc 1296629).

Reference idle (ref-idle.txt, refidle.py over the player's Casts events, GCD 1.2 s): busy 64.1 s (41%), idle 92.0 s (59%) of 156.1 s; 22.3 casts and 35.4 s idle a minute; idle windows of 3 s or more: 0-10.8, 21.1-32.1, 52.7-56.3, 57.5-66.1, 73.1-76.8, 95.7-101.7, 107.0-111.5 (48.2 s). Every one of its 9 Chain Heals has the timestamp of a Healing Stream or Stormstream Totem cast: they are the Lively Totems free casts; the player hard-casts no Chain Heal. Lightning Bolt comes in 5 bursts of 2-4 casts (36-41 s, 113-118 s on Echo of Jawae, 124-126, 137-139, 145-155 s on Nek'zali); Riptide in pairs (both charges) about every 15-30 s. The player simply idles; it does not spend idle global cooldowns on another spell.

Final build (b7e8c456ca), fresh rosters (p-e, q-f), files after3-<bot suffix>-*:
| enc | bot | kill s | players | deaths | raw k/s | raw ratio | eff ratio | damage k/s |
|---|---|---|---|---|---|---|---|---|
| 25 | Hahorxqf | 149.2 | 25 | 0 | 124.3 | 0.90 | 2.05 | 40.9 |
| 26 | Hahorxpe | 142.7 | 25 | 0 | 98.8 | 0.72 | 1.35 | 37.3 |

Casts per minute (enc 25 / 26 ; reference): Lightning Bolt 24.5 / 24.4 ; 6.15. Riptide 6.8 / 4.2 ; 5.0. Chain Heal (hard casts) 5.6 / 1.3 ; 0 hard, 3.46 free. Healing Stream Totem 2.8 / 3.4 ; 2.31. Surging Totem 2.4 / 2.1 ; 1.92. Healing Wave 2.8 / 1.3 ; 1.15. Stormstream 0 / 0.4 ; 1.15. Nature's Swiftness 0.4 / 0.4 ; 0.38. Total 46.6 / 37.8 ; 22.3.

Raw by ability, enc 25 / 26 against the reference (ref-heal.txt): Healing Rain 44.5 / 36.2 (701 / 576 hits) vs 52.3 (851 hits); Chain Heal 29.2 / 20.0 vs 12.8; Riptide 17.1 / 10.9 vs 15.8; Healing Stream Totem 8.7 / 8.4 vs 14.3; Earthliving 8.2 / 8.9 vs 14.1; Stormstream 0 / 3.7 vs 18.6; Healing Wave 6.8 / 3.1 vs 3.4. The 0.72 copy loses on Stormstream (1 cast vs 3), Healing Stream Totem per hit, Earthliving and Riptide (10 casts vs 13).

Other healers, raw ratio (healers-raw-wave3.txt), enc 25 / 26: Priest-Holy 1.05 / 0.89, Paladin-Holy (Getelsith) 0.82 / 0.50, Paladin-Holy (Vlishougels) 1.10 / 0.92, Druid-Restoration 0.83 / 0.98 and 0.81 / 0.51, Discipline 1.13 / 1.11.

Open after round 2:
- Lightning Bolt fills every global cooldown the heal rules leave (24/min against 6.15; damage 3.9-4.3x the reference); the reference idles 59% of the fight. The DSL has no gate that expresses a healer holding its global cooldown (no rate or time-since-cast gate; last_cast_spell_id is the nearest); this is an engine decision, not a threshold.
- Healing Stream Totem raw per hit 6.5-7k against 11.6k at the same hit count: not traced (crit rate or mastery Deep Healing on the totem's heal are the candidates).
- Healing Rain pulses every 2 s unhasted (73920 has neither SPELL_ATTR5_SPELL_HASTE_AFFECTS_PERIODIC nor SPELL_ATTR8_MELEE_HASTE_AFFECTS_PERIODIC in our DB2 copy); the reference's pulses are 1.3-1.7 s apart.

## Round 3: does retail keep the Surging Totem's rain beside a set 2pc rain (log check, no run)

`tools/wcl-ref/wcl-ref events 3470 --difficulty raid-finder --ref YrXcwT3CxzbGtPQg#1 --ability 444995,73920,73921,1298679,1307888,77472,1064 --limit 0` -> ref-rain-events.txt (696 events); ref-rain-window-32-40.txt is the 31.5-40.4 s window. The tool prints every 73921 heal with the player as source (646 of 646), so the two rains are told apart by pulse time and target set, not by source.

Duration: Healing Rain 1307888 applybuff / removebuff per Surging Totem: 10.8 / 35.8, 51.5 / 76.5, 76.8 / 101.8, 105.8 / 130.8, 139.0 / (fight end 156.1): 25.0 s each, the totem's duration; last pulses 35.8, 76.5, 101.8, 130.9, 155.9. Not the 18 s area trigger.

Coexistence: in each of the three windows where a Chain Heal lands inside or just before a totem's rain (the free Lively Totems Chain Heal at 32.1, 101.8, 148.5), a second pulse series on another target set runs beside the totem's, about 8 s long (the 2pc's 8000 ms):
- 32.1 Chain Heal (with the 32.1 Healing Stream Totem). Totem series: 31.6, 32.9, 34.1, 35.4, 35.8 (Mage-Frost#2, Priest-Discipline#25, Druid-Restoration#18, Shaman-Elemental#21, Paladin-Holy#9), removebuff 35.8. Second series: 32.2, 33.5, 34.7, 36.0, 37.2, 38.5, 39.7, 40.3 (Paladin-Holy#13, Paladin-Retribution#3, Mage-Arcane#15, Paladin-Retribution#22, Druid-Balance#7), 8.1 s.
- 101.8 Chain Heal as the third totem's rain ends. Second series 101.8, 103.5, 105.2, 106.9, 108.6; the fourth totem (105.8) pulses 105.8 (12 hits), 107.6, 109.3, 111.0, 112.7 beside it.
- 148.5 Chain Heal inside the fifth totem's rain (139.0): series 148.5, 150.2, 151.9, 153.6, 155.3 and 149.1, 150.8, 152.5, 154.2, 155.9, six hits each.
The 2pc rain does not end or move the totem's: the totem series keeps its cadence and runs to its 25 s removebuff. The change on b7e8c456ca (the totem casts its own 25 s rain; the shaman's 2pc rain is separate) matches the log; no revert.
