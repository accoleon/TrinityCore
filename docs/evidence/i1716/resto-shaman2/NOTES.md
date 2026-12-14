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
