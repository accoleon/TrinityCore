# i1712bq: boss_twin_fangs audit (raid finder)

Sources: warcraft.wiki.gg/wiki/The_Twin_Fangs (via tools/research), DB2 (wowdb2 Spell/SpellEffect/SpellLabel),
reference kills docs/reference/wcl/3421-raid-finder-twin-fangs*.json.

## Findings

| # | mechanic | source | ours before | result |
|---|---|---|---|---|
| 1a | Ravenous Feast: "If Ravenous Feast fails to hit at least $s3 targets all players suffer the full effect" | Spell 1290516 tooltip; SpellEffect 1290516 effect 2 base points 1 (Mythic row 1353241 differs) | not scripted | fixed: strike reaching < effect 2 players strikes every living player for the unsplit 1290662 |
| 1b | Feast split "among players" | tooltip | GetUnitTargetCountForEffect counted every unit | fixed: area targets filtered to players. The pets/guardians hypothesis for the 0.28-0.31 ratio is ruled out: i1712bo logs show every split count equal to the player names struck (e.g. "split among 15", 15 player lines) |
| 1c | Feast damage 0.28-0.32 of the reference | reference kills: per strike (amount+absorbed)/strikes = 0.71-1.0 M over six reference kills, falling per hit as more players are hit (a split); ours ~0.28-0.32 M per strike (sum of `original` per strike, i1712bo after1) with 13-21 players | open | DB2 base points 180 (LFR = default row) give ~0.42 M raw per strike under Ithraz's tuning (Toxic Fumes base 12 -> 28 k per hit in ours vs 28.5 k retail, so the scaling matches); retail needs ~3.9x that. No DB2 field (difficulty row, label, misc values 185574/1302499) explains it; Feasted 1310096 (label 6959 = 1290662) has 0 base points outside Heroic. Not tuned without a source |
| 2 | Uncoiled Wrath 1308583: the surviving serpent gains 1308711 (+10% damage, LFR/Normal row base points 10) every $t1 s | tooltip; SpellEffect 1308583 EffectAuraPeriod 3000 (the wiki's "4 seconds" disagrees; DB2 used); 1308711 CumulativeAura 99 | not scripted | fixed: survivor casts 1308583; spell_twin_fangs_uncoiled_wrath stacks 1308711 every 3 s |
| 3a | raid finder health -20% (hotfix 2026-09-01) | wiki | HealthModifier 1441.99795 = retail health 267146320 read from Warcraft Logs (2026_12_09_01 SQL) | correct by construction: every stored reference report is dated 2026-10-14..2026-11-01, after the hotfix |
| 3b | Eternal Venom overload 50% max health on raid finder | wiki; SpellEffect 1303196 DifficultyID 17 base points 50 (default 85) | the script casts 1303196 from the LFR map, which takes the DifficultyID 17 row | correct; reference: one 1303196 hit, 461 k (amount+absorbed) |
| 4 | Caustic Globule contact 1289201 per hit | DB2 base points 30, Nature, no content tuning, no label (Envenomed 1310360 label 6963 = 1289237 only) | per hit (amount) 66 k vs reference 80.5 k (+absorbed 86.7 k); Toxic Fumes per hit 0.98 of reference in the same pulls | open: the per-second 0.72-0.76 is 0.82 per hit x the longer kill; the remaining 0.82 has no DB2 cause found |
| 5 | Tainted Blood 1310099 (strike effect 1), Bloody Expulsion 1302013 (damage effect 1) | DB2 | not scripted | not in any raid finder reference kill (no damage/cast rows): left out |

Ruptures: after-wave pulls 5 and 6 each had one rupture (1290338, 24-25 players hit): the soak lane gave globule #51 (i5) and #62 (i6)
to the Protection Warrior tank Gelchanes{d,e} 25.5 yd away 4 s after it formed; refused `range` 4.4 s later, no reassignment
(bots-events order rows). Before-wave: 0 ruptures. Controller soak lane, item 1748.
