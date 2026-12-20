# Brewmaster monk: ours against the +24 reference, ranked fix list (item 1903)

Reference: Warcraft Logs `Rq8vjW6TXLaMwYPA#1`, Monk-Brewmaster (actor 1), fight time 0-125 s (route pulls 1-10) unless a
line says "whole run" (1598 active s, `docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk.json`). Ours: the 20
+24 parties of `i1903bm` runs 3-4 (`extract_ours.py` over `$RUNTIME_ROOT/evidence/i1903bm/bots-events-final.sqlite.zst`).
Code: the `bots` branch at `2a75699e3f2`. The reader scripts of this audit are `audit24.py`/`extract_ours.py` here; the
per-volley numbers below come from grouping each ability's damage events into volleys (events within 0.35 s) and counting
the distinct enemies the player damaged within 2 s of the volley ("pack").

## Build (reference player, from the log's talentTree, resolved through TraitNodeEntry/TraitDefinition)

- Hero tree: **Master of Harmony** (Aspect of Harmony 450508, Coalescence 450529, Overwhelming Force 451024, Harmonic Surge
  1270958, Potential Energy 1271048, Purified Spirit 450867, Way of a Thousand Strikes 450965, Clarity of Purpose 451017,
  Mantra of Purity 451036, Balanced Stratagem 450889, Manifestation 450875, Endless Draught 450892, Tiger's Vigor 451041,
  Meditative Focus 1271105).
- Spec: Keg Smash, Breath of Fire, Celestial Infusion 1241059, Purifying Brew, Black Ox Brew, Invoke Niuzao 132578,
  Training of Niuzao, Special Delivery 196730, Dragonfire Brew 383994, Sal'salabim's Strength 383697, Stormstout's Last Keg
  383707, Blackout Combo 196736, Pretense of Instability, Counterstrike, Face Palm, Anvil and Stave (2), Shuffle, Gift of
  the Ox, Improved Blackout Kick, Gai Plin's Imperial Brew, Elixir of Determination, Spirit of the Ox, High Tolerance,
  Quick Sip, Vital Flame 1262659, Heart of the Ox, Bring Me Another (3 nodes: Empty Barrel 1265133), Chi Burst 123986,
  Elusive Footwork, Zen State; class: Improved Touch of Death, Chi Transfer, Ring of Peace, Tiger's Lust, Detox, ...
- Gear: tier set 2061 five pieces (head, shoulder, chest, hands, legs) = 2pc 1296617 + 4pc 1296618; trinkets Voracious
  Heart of Ula'tek 270175 (on use 1297761, Devour Morsel 1305374) and Twisted Horror's Tendril 281215 (1310404/1310446);
  Band of the Swarmcaller 281029 (Call the Swarm 1310082 -> Acidbrood Scourge 1310088); Aqirbane Reliquary 268265 (Ward of
  the Uncoiled 1305838: zone damage reduction only); Abyssal Broodfiend's Bardiche, Amani Summoning Shawl, Anguine Gyre,
  Silvermoon Agent's Sneakers/Deflectors (crafted) carry no ItemEffect. Enchants: Rite of the Hash'ey (weapon), Mark of the
  Worldsoul, Eyes of the Eagle x2, Shaladrassil's Roots, Empowered Hex of Leeching, Silvermoon's Mending, Eye of the Lynx.
  Runes 1279599 1279603 1287555 1279613 1279614 (stage file). Our bots are staged from this same stage file.

## The main term is not a Brewmaster defect: pack size

Every area ability of ours strikes the same share of the pack around it as the reference's; ours fights packs of 2.2-2.9
enemies, the reference 12-13.

| ability | ref targets/volley | ref pack | ref share | ours targets/volley | ours pack | ours share | ours at 7+ pack: share |
|---|---|---|---|---|---|---|---|
| Keg Smash 121253 | 10.19 | 11.95 | 0.85 | 2.24 | 2.51 | 0.93 | 6.54/8.93 = 0.73 |
| Breath of Fire 115181 | 11.22 | 13.17 | 0.83 | 1.91 | 2.43 | 0.86 | 5.26/8.89 = 0.59 |
| Overwhelming Force 452333 | 10.52 | 13.30 | 0.79 | 1.88 | 2.20 | 0.90 | 5.23/8.92 = 0.59 |
| Harmonic Surge 1271011 | 13.07 | 13.53 | 0.96 | 2.16 | 2.26 | 0.97 | 8.09/8.87 = 0.91 |
| Special Delivery 196733 | 11.80 | 13.28 | 0.87 | 2.48 | 2.81 | 0.94 | 6.47/9.48 = 0.68 |
| Dragonfire Brew 387621 | 11.81 | 13.50 | 0.86 | 1.91 | 2.48 | 0.86 | 4.56/9.35 = 0.49 |
| Fiery Shrapnel 1301619 | 11.39 | 12.61 | 0.90 | 2.21 | 2.42 | 0.95 | 6.40/8.93 = 0.72 |
| Aflame 1301418 | 10.24 | 12.93 | 0.78 | 2.12 | 2.38 | 0.94 | 5.63/9.19 = 0.61 |
| Chi Burst 148135 | 7.20 | 15.00 | 0.54 | 2.00 | 2.35 | 0.89 | 5.80/8.80 = 0.66 |

So Harmonic Surge (63k/s lost), Overwhelming Force (36k), Special Delivery (33k), Aflame (31k), Keg Smash (27k: 2.2 hits per
cast against 10.2), Chi Burst, Dragonfire Brew and Coalescence are implemented correctly and lose on pack size (the route's
chained pulls, item 1903's route work), not on their scripts. Keg Smash has no target cap: DB2 121253 EFFECT_1 is an 8 yd
area round the target, `SpellMgr.cpp:5784` gives it a sqrt(5/N) reduction above 5 (DB2 EFFECT_6 = 5); ours lands 21.1k
per hit at 7+ against the reference's 19.2k. Overwhelming Force (`spell_monk.cpp:1531`, 15% of Tiger Palm and Blackout
Kick, line in front, sqrt above 5) matches DB2 451024 and SimulationCraft's `overwhelming_force_t`. Harmonic Surge
(`spell_monk.cpp:1237`, `:1905`: 55% per Potential Energy charge, 12 yd, sqrt above 5) matches SimulationCraft's
`harmonic_surge_t`; its rate also follows Celestial Infusion (row 4 below).

Inside 7+ packs ours strikes a smaller share (0.49-0.73 against 0.78-0.90) with the frontal and target-centred abilities:
row 5.

## Ranked fix list

### 1. Niuzao never Stomps (MISSING 227291; 15.2k/s lost, 20.0k/s at 7+ targets)
- Reference: 5 Stomp volleys in the window, 15.4 enemies each (pack 16.6), 21.3k per hit; Invoke Niuzao once (0.49/min
  whole run, 19.7% uptime). 5 Stomps = the reference's Blackout Kicks during Niuzao's 25 s.
- Mechanic: DB2 132578 "Summons an effigy of Niuzao ... that attacks your primary target and Stomps when you cast Blackout
  Kick, damaging all nearby enemies"; 227291 is 8 yd round Niuzao (TARGET_SRC_CASTER + TARGET_UNIT_SRC_AREA_ENEMY), 5 s
  cooldown. SimulationCraft `blackout_kick_t::execute`: `if (buff.invoke_niuzao->check()) niuzao->stomp->execute()`.
- Ours: no code references 227291 (src/, sql/, contrib/); `spell_monk_blackout_kick` (`spell_monk.cpp:1566`) has no Niuzao
  hook; the guardian 73967 only swings (ours Niuzao melee 13.6k per hit against the reference's 3.6k).
- Fix (`spell_monk.cpp`, SpellScript on 205523): AfterCast, when the monk has 132578, find its summoned 73967 guardian and
  have it cast 227291 (triggered; the guardian's own 5 s cooldown is DB2's). Optionally check why our Niuzao's swing is 3.8x
  the reference's (guardian damage scaling).
- Check: slice, Brewmaster at five or more dummies stacked within 8 yd, Invoke Niuzao, then Blackout Kick: one 227291
  volley per Blackout Kick (5 s cooldown), each striking every dummy within 8 yd of Niuzao.

### 2. Breath of Fire never applies its burn (MISSING 123725; 7.2k/s lost, 9.1k/s at 7+; plus 5% less damage taken)
- Reference: 108 tick volleys, 4.2 enemies each; 1.7k per tick; 1.5% of its damage.
- Mechanic: DB2 115181 has one effect (cone damage); its text: "Targets affected by Keg Smash will also burn, taking
  $123725o1 Fire damage and dealing $123725s2% reduced damage to you for $123725d" (123725: 12 s, 2 s period, EFFECT_1 -5%
  damage dealt to the monk). SimulationCraft `breath_of_fire_t::impact`: `if (td->debuff.keg_smash->up())
  dot->execute_on_target`. Special Delivery's 196733 aura also reads "vulnerable to Breath of Fire".
- Ours: nothing casts 123725 (only `spell_monk.cpp:890` reads it for the damage reduction); `spell_monk_breath_of_fire_dragonfire_brew`
  (`:1612`) is the only 115181 script besides the 2pc.
- Fix (`spell_monk.cpp`, new SpellScript on 115181, AfterHit/OnEffectHitTarget EFFECT_0): if the hit unit carries 121253
  (or 196733) from this monk, cast 123725 on it (triggered). Register in the `spell_script_names` SQL beside
  `spell_monk_breath_of_fire_dragonfire_brew`.
- Check: slice, Keg Smash then Breath of Fire on 3 dummies; 123725 on each, ticking every 2 s (hasted) for 12 s; a dummy
  hit by Breath of Fire without Keg Smash gets none.

### 3. Celestial Infusion cadence (2.0 casts/min ours against 3.3 in the window, 2.4 whole run)
- Reference: 64 casts in 1598 s; Potential Energy 1270990 up 60.8%; Aspect of Harmony 450711 17.4% uptime.
- Mechanic: each Celestial Infusion grants Harmonic Surge 1270958 EFFECT_4 = 2 Potential Energy charges (Keg Smash grants
  1), and starts the vitality draw that deals Aspect of Harmony 450763. Ours: charges per minute = Keg Smash 9.7 + 2 x 2.0
  = 13.7 against the reference's 11.6 + 2 x 3.3 = 18.2 (0.75), which with the pack term gives Harmonic Surge's 0.16.
- Ours: `268_brewmaster.dsl:42` (pool at 95% of maximum health) and `:76` (filler, pool at 10%), both need 450711 down and
  the victim within 8 yd.
- Fix (DSL, proposed): fit the pool floor to the reference's 2.4/min over a whole run (`wcl-ref casts` per pull), e.g.
  the 95% row at a lower pool or on Potential Energy below its cap; keep "no cast while 450711 is up".
- Check: +24 run, Celestial Infusion per in-combat minute 2.4-3.3; Harmonic Surge charges per Surge (the spell.monk debug
  line `Harmonic Surge 1271011: ... spends N`) rises.

### 4. Touch of Death on a 15% target (4.6k/s lost; 12.7k/s at 7+)
- Reference: 1.05M per hit (= the monk's maximum health: a creature with less health than the monk dies outright), 0.41/min
  whole run. Ours: 563k per hit (overkill excluded), 0.5/min.
- Ours: `268_brewmaster.dsl:80` casts at `target_hp_pct <= 15`; the core already marks a valid target with 1221044 whenever
  its health is below the monk's maximum health (`spell_monk.cpp:6053`, `spell_monk_improved_touch_of_death`), and
  `spell_monk_touch_of_death` (`:6099`) deals the creature's whole health then.
- Fix (DSL): `when victim and knows(322109) and target_aura(1221044) and ready(322109) -> cast 322109 victim` (the 15% row
  stays as the fallback against bosses through the same aura).
- Check: Touch of Death damage per hit near the monk's maximum health on +24 trash.

### 5. Share of a big pack struck (Breath of Fire 0.59, Overwhelming Force 0.59, Dragonfire Brew 0.49, Keg Smash 0.73 at 7+ packs, against 0.83/0.79/0.86/0.85)
- Ours: Breath of Fire is a 12 yd cone (DB2 TARGET 104), Overwhelming Force a line of the monk's combat-reach width
  (`spell_monk.cpp:1553` `HasInLine(enemy, enemy->GetCombatReach(), caster->GetCombatReach())`), Keg Smash 8 yd round the
  target. The reference's 0.79 for the line says retail's line is wider than ours or the pack is stacked in front of it.
- Fix (layer: bot facing/positioning, proposed): face the pack's centre, not the victim, when 5+ enemies are in melee
  (`facing` events); then, if the line share stays under the reference's, widen the Overwhelming Force line (fitted to the
  reference's 0.79 and labelled so).
- Check: per-volley share at 7+ packs (this audit's volley reader) for 115181/452333/387621 at 0.75 or more.

### 6. Keg Smash 9.7 casts/min against 11.6 (10.7 whole run)
- Ours spends Energy on 16.1 Tiger Palm/min (reference 8.3, whole run 10.6 = about one per Blackout Kick). The filler row
  `268_brewmaster.dsl:87` (90 Energy) should not starve Keg Smash; the lower rate is more likely time out of the 15 yd
  range or movement. Proposed check before any change: `rotation cast_refused` reasons for 121253 in `i1903bm`.

## Implemented correctly (with the evidence above)

Keg Smash (radius, sqrt above 5, primary +50% and Stormstout's Last Keg `spell_monk.cpp:1490`), Sal'salabim's Strength
reset, Potential Energy/Harmonic Surge, Overwhelming Force, Special Delivery (`:2062`, `:2089`: keg on a Brew, 8 yd),
Dragonfire Brew (`:1612`), Chi Burst (`:2311`), Empty Barrel/Bring Me Another, Aspect of Harmony/Coalescence/Purified
Spirit (`:1727`, `:1136`; ours-only Purified Spirit 450820 2.4k/s is the draw's remainder expelled on small packs, where
the 40% draw does not spend the pool), tier set 2pc/4pc (`:6480`-`:6600`: Hot Potato -> Fiery Shrapnel -> Scorched + In
Flames/Aflame; 4.6 Aflame pulses per Fiery Shrapnel), Touch of Death damage rule, Acidbrood Scourge, Devour Morsel
(Voracious Heart used: ours Devour Morsel 1.6k/s against 1.1k), Twisted Horror's Tendril, runes (Rune of Unleashed Fire,
Lingering, the Versatile Warrior), Arcanoweave Insight.

## Not resolved

- Venomcursed Mastery 1307922 (40% uptime on the reference) has no code; its source is not in the reference's gear
  ItemEffects (it is not a proc of these items or gems); Venomcursed Ascendance 1317581 is in `spell_item.cpp`.
- Our Niuzao's melee per hit is 3.8x the reference's (no loss, a scaling question).
