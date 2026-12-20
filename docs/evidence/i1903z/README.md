# i1903z: the rest of the reference Brewmaster's talents and passives (item 1903)

Base: bots cc1b232fe54 with i1903v's two commits rebased on it. Reference: Monk-Brewmaster#1 of Rq8vjW6TXLaMwYPA#1
(`../i1903w/den-key2.stage`). Offline run: build, one boot, no staged fight.

## Per talent (i1903v / now)

| talent | i1903v | now | how (spell_monk.cpp unless noted) |
|---|---|---|---|
| Harmonic Surge 1270958 + Potential Energy 1271048 | missing | script | Potential Energy 1270990 stacks: Keg Smash +1, Celestial Brew/Infusion +EFFECT_4 (2); Tiger Palm (or Vivify) spends all on 1271011 (EFFECT_0 55% per charge, others around the target, sqrt(5/N) above 5) and 1271045 (5 injured allies, EFFECT_2 10% per charge) |
| Aspect of Harmony 450508 | missing | script + spell_proc | pool = talent EFFECT_4 (shown by 450521/450711); 12% of damage, 6% of effective healing; Celestial Brew/Infusion starts 450711 (10 s): each hit draws 100% of its damage as residual 450763 |
| Coalescence 450529 | missing | script | Keg Smash adds nothing; outside 450711 it draws 100% of its damage as 1292919; other vitality +50% |
| Purified Spirit 450867 | missing | script | 450711 ending expels the rest as 450820 split over the enemies within 40 yd |
| Way of a Thousand Strikes 450965 | missing | script | +30% vitality from Blackout Kick, Tiger Palm, Rising Sun Kick |
| Clarity of Purpose 451017 | missing | script | Purifying Brew stores 300% of AP (with versatility) |
| Mantra of Purity 451036 | e0 core | script | e0 (+10% purify) core; 451253 after Purifying Brew prevents the next staggered damage, sized 451036 EFFECT_2 (100%) of AP - proposed, the tooltip `$<value>` is not in the client data |
| Special Delivery 196730 | proc did nothing | script | only Brews proc it; 196734 tosses 196732 at the victim (or one enemy in combat within 20 yd) |
| Balanced Stratagem 450889 | buffs core, no trigger | script + spell_proc | cast of Blackout Kick/Keg Smash/Spinning Crane Kick/Tiger Palm grants 451508 and spends 451514; Breath of Fire/Chi Burst/Crackling Jade Lightning/Expel Harm/Soothing Mist/Vivify the reverse (spent 600 ms after the cast) |
| Flurry Strikes 450615 | - | not applicable | Shado-Pan keystone, granted by the other hero tree; the reference deals no Flurry Strike 450617 damage |
| Anvil and Stave 386937 | missing | script + spell_proc | dodge or miss taken: Brews -0.5 s, 50% less per further attacker (5 counted) |
| Quick Sip 388505 | missing | script | each 3 s of Shuffle granted purifies 8% of the pool |
| Elixir of Determination 455139 | trigger core, absorb 0 | script | 455179 absorbs max(8% max health, 30% of the last Purifying Brew's cleared damage); 455180 gates it |
| Gift of the Ox 124502 | missing | script + spell_proc | a Healing Sphere per max health of damage taken (before absorbs/Stagger), at most 5; expiring (30 s) heals 178173, Expel Harm draws all in as 124507 |
| Spirit of the Ox 400629 | missing | open | no proc chance in the client data (no SpellAuraOptions row); SimulationCraft uses the client proc data |
| Elusive Footwork 387046 | e2 core | script | a critical Blackout Kick adds EFFECT_1 more Elusive Brawler stacks |
| Fortifying Brew 388917, Expeditious Fortification 388813 | - | core | label 2355 is on 120954; family mask 0x100000 matches 115203 |
| Celestial Brew 322507 | - | script | same Aspect of Harmony / Harmonic Surge hook as Celestial Infusion (the reference takes Celestial Infusion) |
| Transcendence 101643, Linked Spirits 434774 | - | core / open | the spirit summon and Transfer are core; Linked Spirits (tether to an ally) is not done - no rotation casts Transcendence |
| Ring of Peace 116844 | AT without script | script + SQL | at_monk_ring_of_peace: an enemy entering area trigger 718 is knocked out by 142895 |
| Chi Burst 123986 | AT without behaviour | script | the line (460485 EFFECT_0, 40 yd) is resolved at cast: 148135 on enemies, 130654 on the monk and allies, sqrt(5/N) above 5 |
| Chi Transfer 1272452 | missing | script | Touch of Death heals 60% of its damage |
| Peace and Prosperity 450448 | - | core | family mask 0x8 (word 4) matches Ring of Peace |
| Strength of Spirit 387276 | missing | script | Expel Harm heals up to +100% by missing health |
| Vivacious Vivification 388812 | - | core | spell_proc row triggers 392883 |
| Tiger's Vigor 451041 | missing | script | Tiger's Lust takes 5 s off Roll and Chi Torpedo |
| Roll Speed Controls 157361 | - | core | spell_monk_roll_aura sets the roll speed |
| Flow of Chi 450569 | e4 missing | script | the 1 s periodic keeps the band's bonus (450574 / 450572 / 450571) |
| Breath of Fire 115181 | all targets full | core fix (SpellMgr.cpp) | one target full, the others sqrt(1/N): the reference's 6-7-target casts hit the others for 0.41/0.39 of the full hit |
| Breath of Fire 123725 EFFECT_1 | not applied (aura 269 is MOD_IGNORE_TARGET_RESIST here) | script | in Stagger's absorb: a burning enemy deals 5% less to the monk |
| Covenant passives 321076-321079 | - | skipped | out of scope |

Rotation `contrib/bots/rotations/native/268_brewmaster.dsl`: with Aspect of Harmony, Celestial Infusion is cast on cooldown
in combat (it starts the draw and grants Potential Energy; the reference keeps 450711 up on 25% of its damage events).
The bot drinks Purifying Brew, Black Ox Brew, Celestial Infusion and Fortifying Brew; Special Delivery's missing hits were
196734 having no script, not missing brews.

## Checks

- `boot.check` / `boot-check.txt` (boot of 2d0c84cab7f): 7 PASS - no monk script fails Validate() or lacks its hook's effect, no new spell id is
  missing, the migration row is RELEASED, 19 script rows, 4 spell_proc rows, the Ring of Peace area trigger script.
- `perhit_model.py` / `perhit-model.txt`: the reference's unmitigated normal hits against this build's multipliers. The
  implied AP x pctDone is 8,015-8,758 for Tiger Palm, Keg Smash, Blackout Kick, Breath of Fire and Harmonic Surge (within
  +-5%), so the per-ability multipliers agree; ours 6,323 (i1903v before log) gives 0.72-0.79 on every ability - the
  remaining gap is the bot's attack power and damage done percent, not a spell.
- `talent-audit-after.txt` (SQL replay; it does not see this migration's script rows, so Special Delivery, Anvil and Stave and
  Balanced Stratagem still read dummy-unhandled there - the slice DB has the rows, boot.check line 5).

## Magic damage taken (reference 0.715 of unmitigated before absorbs)

`ref-taken.json` magic hits (Earth Bolt, Spoiled Supplies, Toxic Spores; 37 events) all sit at 0.67-0.79 with no Fortifying
Brew, Dampen Harm or Diffuse Magic. Up on them: Breath of Fire 123725 on the source (-5%, fixed here), Elemental
Resistance 462568 (-6% Nature, a Restoration Shaman's Healing Stream Totem - party dependent), Calming Presence 388664 (-3%,
core), versatility (Warding Incense 1271545 +5%, Rune of the Versatile Warrior 1287770, gear), and Flow of Chi 450572 (-5%
between 35% and 90% health, fixed here; the reference is mostly above 90% with 450574). 0.95 x 0.94 x 0.97 x (1 - vers/2)
leaves about 0.80 before versatility; the rest is versatility and the shaman's totem, which the staged party must supply.

## Still open

- Spirit of the Ox 400629: no proc chance in the client data.
- Transcendence: Linked Spirits 434774 (ally tether): no bot casts Transcendence.
- Mantra of Purity absorb size: proposed 100% of AP until the tooltip formula is read.
