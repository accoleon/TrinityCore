# i1903aj: item effects of the five Den of Nalorakk reference players (item 1903)

Base: bots 4640dc8aab9 (slice/i1903ab tip). Offline audit, implementation, one boot, staged copies of
`../i1903ab/den-key2.stage` (suffix `j` on build b79819b6859, before the healer role multiplier; suffix `k` on the final build ab52909bbeb5) read back on trash; no
boss fight. Reference: Warcraft Logs Rq8vjW6TXLaMwYPA#1 (+24), `wcl-ref buffs 12825 --offline`, `wcl-ref events --ability`.
Slice loggers: `Logger.spells.{items,monk,druid,ppm}=2,Server`.

## Audit (`item-audit.py`, output `item-audit-before.md` / `item-audit-now.md`)

`item-audit.py <stage> <tree>` lists per bot every spell its gear carries: ItemXItemEffect/ItemEffect, bonus lists of type
ITEM_EFFECT_ID (23), SpellItemEnchantment equip/combat/use spells of the enchants and gems, ItemSetSpell by piece count and
spec; each spell gets talent-audit's per-effect verdict (its `Auditor`), proc chance, RPPM with modifiers, proc cooldown and
spell_proc row. Limits: a script registered with `RegisterSpellScriptWithArgs(..., "name")` or attached to another spell
(the set bonuses hooked on Breath of Fire / Keg Smash / Incarnation) still reads dummy-unhandled.

| effect (players) | before | now | reference | ours |
|---|---|---|---|---|
| Call the Swarm 1310082, Band of the Swarmcaller (Brewmaster, Feral, Arms) RPPM 3 haste | dummy, no damage | `spell_item_call_the_swarm`: Acidbrood Scourge 1310088 at the target, item-level amount x $<rolemult> | single-target hit Feral 7771, Arms 7591, Brewmaster 6284; 0.6-1.0% of damage | 6884 x versatility = 7771 (Feral 1.129), 7591 (Arms 1.103); Brewmaster 4543 (x0.66) |
| Void Eruption 1310208, armor bonus 14049 (Restoration, Feral, Arms, Outlaw) RPPM 4 haste | dummy, no damage | `spell_item_void_eruption`: 1310209 around the target | single-target Feral 5762, Outlaw 6536, Arms 5694, Restoration 4178; 0.6-4% | 5163 (x0.66 = 3407 for Restoration) x versatility |
| Zatha'tek, Breath of Corruption 1298023 (Outlaw off hand) RPPM 2.5 | dummy, no damage | `spell_item_zathatek_breath_of_corruption`: 1305395 + Necrotic Tear 1305391 stack (+5% each) | first hit 19958, single-target median 22849; 0.44% | 16655 (+5%/stack); hits 22763 / 21576, crits 78179 / 72389 |
| Voracious Heart of Ula'tek 1297761 (Brewmaster, Feral) | Devoured Strength outlived the buff (98.6% vs 17.7%); Devour Morsel full damage for the tank | Devoured Strength removed with the buff; Devour Morsel x $<rolemult> | Brewmaster Devour Morsel 15282 per hit | was 25350 per hit (i1903ab), now x0.66 |
| Brewmaster 12.1 2pc 1296617 / 4pc 1296618 | dummy: no Hot Potato, Fiery Shrapnel, Scorched, In Flames | Breath of Fire -> Hot Potato 1301477; Keg Smash spends it on Fiery Shrapnel 1301619; 4pc: Scorched 1301410 on each enemy hit, In Flames 1301417 = area trigger 43497 (8 yd, Aflame 1301418 every 1 s + expiry pulse) | Aflame 6.2% + Fiery Shrapnel 1.3% of Brewmaster damage; Hot Potato uptime 57.8%; Aflame unmitigated median 2046 | Aflame mean 2803 (36 hits), Fiery Shrapnel 7166 (12) on trash |
| Feral 12.1 2pc 1296605 | dummy | counts combo points spent during Incarnation 102543 / Berserk 106951; Halazzi's Fury 1301600 for 1000 ms per point (750 with Incarnation + Ashamane's Guidance 391548) | Halazzi's Fury 55.6% uptime, 15 applications (61 s each) | trash: 33 points -> 24.75 s, 28 points -> 21.0 s |
| Feral 4pc 1296606 (+10 s Incarnation), Outlaw 2pc 1296588 (Dispatch +15%), Arms 2pc/4pc, Outlaw 4pc, Restoration 2pc/4pc | spell modifiers / existing scripts | unchanged (core modifiers; spell_warrior/rogue/shaman scripts) | Winding Up 62%, Fang Strike 8.1%, Condensation 31.5% | Winding Up, Fang Strike, Condensation present (i1903ab) |
| Powerful Eversong Diamond 1258209 (Arms) | dummy, amount 0 | `spell_item_eversong_diamond`: effect 0 x unique Midnight gem colors (ItemNameDescriptionID 14262/14276/14277/14278) on crit damage / crit healing | - | 4 colors -> +0.6% |
| Telluric Eversong Diamond 1258210 (Restoration) | dummy, amount 0 | same script, maximum mana | - | 4 colors -> +4% |
| Venomcursed Ascendance/Haste/Mastery/Critical Strike, Twisted Horror's Tendril, Jan'thrazet, Rite of the Hash'ey, Arcanoweave Lining, Guillotine / Venomfang / Bite of Zul'jan, Soulcoiler, Ward of the Uncoiled, Eyes of the Eagle, stat enchants, Omnium Folio runes | script / core | unchanged | see `bots-stats-run*.txt` | all present on trash |
| Eye of the Lynx 1315099 (delves only), Empowered Hex of Leeching / Rune of Avoidance helm procs (outdoor kills) | dummy | not implemented: no effect in a dungeon (the stat part is the enchant's) | Farstrider's Step 0.0% | - |

## Reference uptime vs ours (`wcl-ref buffs`, i1903ab Hoardmonger window and this run's readback)

RPPM is SpellInfo::CalcProcPPM with the haste modifier (spells.ppm lines: Call the Swarm ppm 3.36-4.51 = 3 x (1 + haste)). The
high Venomcursed uptimes of i1903ab's 30 s boss window (80-99% vs the reference's 30-38%) come from the retail formula itself:
`since_attempt` is capped at 10 s and the bad-luck factor grows with `since_proc`, so the first attempt after a gap between
pulls procs at 100% (`PPM proc 1317582 ... chance 100.00 since_attempt 71.00 since_proc 109.82`, debug-lines-run1.txt). A +2
run of short trash pulls with gaps sits at the start of each window; not a code defect.

On-use trinkets: Voracious Heart of Ula'tek used every ~100 s by Brewmaster and Feral in i1903ab (5 uses in 846 s; reference 16 in
1646 s); Soulcoiler Ritual Vessel once per run on the Restoration Shaman (reference 12 in 1646 s, Soulcoil Barrier 6-10% on all
five) - open.

## Check

`item-procs.check` on the suffix-k copy: 9/9 PASS (`item-procs.check.out`). `bots-stats-run2.txt`: Halazzi's Fury, Devoured
Strength with the Voracious Heart buff, Devastating Power, Venomcursed buffs, Soul Fang Alacrity, Rites, Omnium Folio runes.
`proc-damage-run2.txt`: proc damage per bot on trash (telemetry).

## Open

- Soulcoiler Ritual Vessel use cadence on the healer (1 vs 12 per run).
- Breath of Corruption crits 3.4x the normal hit (78179 vs 22763), more than a 2x crit; not traced.
- Fiery Shrapnel: no reduction for the additional targets ("reduced damage to additional targets"); ours mean 7166 vs the
  reference's unmitigated median 1718 (p90 4741).
- Liquid Luster / Lustrous Gleam 1295132 (a potion, 10.8-12.6% on Arms, Outlaw, Restoration) and Prismatic Bauble 223143 are
  consumables or outside the gear; Warding Incense 1271545 is i1903ac's.
- item-audit.py: names registered with RegisterSpellScriptWithArgs and set bonuses scripted on other spells read as dummy.
