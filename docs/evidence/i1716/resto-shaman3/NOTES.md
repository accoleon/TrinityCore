Restoration Shaman round 3 on raid finder Nek'zali (3470), slice i1716rs3, against YrXcwT3CxzbGtPQg#1 (Shaman-Restoration actor 10, 137.8 k/s raw). Rosters remeasure6 p.stage / q.stage with fresh suffixes per wave; Bot.Stage.SkipFinderItemLevel = 1, Bot.Raid.Enabled = 1. Before = round 2 enc 25/26 (resto-shaman2).

Files: hits.py (Healing Rain 73921 hits per pulse), ns.py (Nature's Swiftness and its consumer, Stormstream Totem, Riptide spread, Chain Heal / Healing Wave), ours.py and rawheal.py (round 2's), <wave>-ours.txt, <wave>-hits.txt, final-ns.txt, <wave>-<roster>-ref-players.txt, <wave>-<roster>-rawheal.json, waveA-healers-raw.txt, healers-raw-final.txt (waves C and final), ref-ns-riptide-events.txt (wcl-ref events), healing-rain-mods.txt, buffs-midfight.check (+ output), kills.check (+ output), closed-kill-lines.txt.

| side | build | enc | bot | kill s | deaths | raw k/s | raw ratio | eff ratio | rain hits | hits/pulse | pulses | Surging | Projection |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| before | b7e8c456ca | 25 | Hahorxqf | 149.2 | 0 | 124.3 | 0.90 | 2.05 | 701 | 5.70 | 123 | 6 | 0 |
| before | b7e8c456ca | 26 | Hahorxpe | 142.7 | 0 | 98.8 | 0.72 | 1.35 | 576 | 6.40 | 90 | 5 | 0 |
| A cluster + projection | a3c154a6db | 1 | Hahorxpg | 138.6 | 0 | 84.3 | 0.61 | 1.05 | 579 | 5.97 | 97 | 6 | 4 |
| A | a3c154a6db | 2 | Hahorxqh | 148.2 | 0 | 90.4 | 0.66 | 1.16 | 724 | 6.14 | 118 | 6 | 4 |
| C + buffs, guide order, NS rules | 98a191c1f1 | 7 | Hahorxpk | 149.8 | 0 | 91.7 | 0.67 | 1.54 | 445 | 6.18 | 72 | 2 | 3 |
| C | 98a191c1f1 | 8 | Hahorxql | 141.5 | 0 | 80.7 | 0.59 | 1.19 | 468 | 6.16 | 76 | 4 | 2 |
| final + NS charge drop, stack fix | 3e53b263a7 | 9 | Hahorxpm | 148.4 | 0 | 101.9 | 0.74 | 1.29 | 648 | 5.94 | 109 | 6 | 3 |
| final | 3e53b263a7 | 10 | Hahorxqn | 142.9 | 0 | 104.7 | 0.76 | 1.48 | 605 | 6.05 | 100 | 5 | 3 |
Reference: 593 own 73921 heal events in 104 pulses (5.70 per pulse; the Healing table counts 851 hits), Surging Totem 5, Totemic Projection 1 (12.5 s, 1.7 s after the first totem).

Findings:
- Surging Totem effectiveness: 455630 effect 2 is SPELL_AURA_ADD_PCT_MODIFIER (op 0) +10 on class mask [2]=0x800000, which is Healing Rain 73921's. 455630 is the trait spell of the Surging Totem node (TraitDefinition 122486/131947, visible 444995), so the shaman carries it; a totem's heal goes through Unit::SpellHealingBonusDone of its owner and WorldObject::GetSpellModOwner returns the owner, so the totem's 73921 gets it. healing-rain-mods.txt: 73921 HealingAndDamage pct 1.3915 = 1.15 (Restoration Shaman 137039) x 1.10 (455630) x 1.10 (Soothing Rain 1252874). No code needed.
- Totemic Projection 108287 had no script (effect 1 dummy at the destination); spell_sha_totemic_projection moves the shaman's totems, and a Surging Totem's rain pulses at the totem. Gates ally_cluster(radius, range), ally_cluster_count(radius, range), own_summon_allies(entry, radius).
- Nature's Swiftness 378081 had no spell_proc entry (an add-percent-modifier aura gets none by default), so its charge never dropped: the buff stayed for the whole fight and every Nature spell was instant and free. Round 2's 0.90 ran with that. Fixed by a spell_proc row (as Ancestral Swiftness 443454's: cast phase, PROC_ATTR_REQ_SPELLMOD). The cooldown starts on consumption (SPELL_ATTR0_COOLDOWN_ON_EVENT correction), and the consuming spell grants the Stormstream Totem (spell_sha_swiftness_stormstream replaces the activation proc on 1267120).
- Therazane's Resilience 1217622: effects 1/2/5/6 are -99 MaxAuraStacks/Doses on Earth Shield (mask [1]=0x400) and Water Shield ([1]=0x20); Aura::CalcMaxStackAmount went to 9-99 = -90 and the stack stored as 166 (wave C snapshot). Clamped to 1; buffs-midfight.check reads stack 1. Effect 0 is +15% healing on 379 (mask [2]=0x40), effects 3/4 +15% on Water Shield points 1/0, effect 7 is +800% on Water Shield effect 1 (mana per 5, PointsIndex1), not a duration. Water Shield and Earth Shield never lost charges (no spell_proc row uses stacks for charges).
- Earth Shield 974 / 383648 had no script: no 379 heal. spell_sha_earth_shield_aura heals on damage taken at the DB2 proc cooldown; 974 on the shaman with Elemental Orbit becomes 383648, which is no longer an exclusive Elemental Shield beside Water Shield. Final wave: 379 on the tank and the shaman (wave C: Hahorxpk 26 on Doukrathpk, 16 on itself).
- Instinctive Imbuements 1270350: effect 1 (+3 PointsIndex2 on Water Shield, the Intellect) is data-driven (bots stats: Water Shield eff 2 type 137 amount 3). spell_sha_instinctive_imbuements casts the known imbuements and Earth Shield 383648 with Elemental Orbit. Pre-pull snapshot (wave C): Water Shield, 383648, Earthliving 382022 + main-hand enchant 6498 on both shamans before the pull.
- Skyfury 462854: cast once pre-pull; 1-2 raid members carried it in the snapshots. Not traced.
- Chain Lightning 188443: the staged Restoration build does not know it (bots knows Hahorxpk 188443 = 0); its 2-enemy rule never fires.
- Nature's Swiftness consumers (final-ns.txt): Riptide, Lightning Bolt, Surging Totem 444995 (a Nature spell its modifiers touch) - not Chain Heal or Healing Wave, because nobody was at 80 percent when it came off cooldown. Reference: 1 cast, consumed by Healing Wave.
- Riptide spread: 9-10 casts on 6-8 distinct targets (reference 13 on 10). Chain Heal hard casts 5-6 (reference 0 hard, 9 Lively Totems), Healing Wave 0 (reference 3).
- Consumables: use_item drink/food/heal_potion/mana_potion/healthstone/flask exist (contrib/bots/rotations/_shared/recovery.dsl, BotConsumables.cpp); no augment rune or vantus rune category.

Other healers' raw (healers-raw-final.txt), enc 9 / 10: Priest-Holy 0.81 / 0.34, Paladin-Holy 0.71 / 0.36 and 0.91 / 0.72, Druid-Restoration 0.84 / 1.13 and 0.44 / 0.53, Discipline 1.21 / 1.18.
