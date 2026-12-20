# i1903v: Brewmaster talents and passives against the reference build (item 1903)

Base: bots 5c73111ea44. Reference: Monk-Brewmaster#1 of Rq8vjW6TXLaMwYPA#1, the build of `../i1903l/den-key2.stage`.

## Audit

- `talent-audit-own.txt` (`talent_audit.py`, from the staged bot's character_trait_entry, the world spell_script_names and the
  boot's Validate() lines): every talent, hero talent, spec spell and mastery -> script / core / DUMMY-NO-SCRIPT, with effects.
- `talent-audit-after.txt`: `tools/talent-audit/talent-audit --stage ../i1903l/den-key2.stage --bot brewmaster --tc <slice tree>
  --server-log <boot log>` after the change (the tool counts a talent read by another spell's script as dummy-unhandled
  when the script does not name its effect).
- `ref-brm.txt` (`ref_brm.py`): the reference's damage share per ability and buff uptime on its damage events.
- `ref-taken-mitigation.txt`: the reference's damage taken before absorbs over unmitigated, by school: physical 0.542,
  magic 0.715. `taken_compare.py`/`taken-before.txt`: per-hit damage taken ours (+2) against the reference (+24): not
  comparable in absolute terms (key level), kept only as the tool.
- `prehit-before.txt`: i1903q's `prehit_compare.py` on the before dmgcalc lines (Tiger Palm 0.49, Keg Smash 0.34,
  Blackout Kick 0.75, Breath of Fire 0.67; Harmonic Surge, Empty Barrel, Aspect of Harmony, Coalescence, Special Delivery,
  Purified Spirit, Dragonfire Brew: no hit of ours).

## Implemented (spell_monk.cpp)

| talent | what | source |
|---|---|---|
| Keg Smash 121253 EFFECT_7, Stormstout's Last Keg 383707 | primary target x1.5, x1.5 again (pctDone 1.2747 -> 2.868 on the primary target line) | simc keg_smash_t target_multiplier |
| Training of Niuzao 383714 | 383733 = 5 mastery points per Stagger level (Light 1, Moderate 2, Heavy 3) | simc training_of_niuzao_buff_t |
| Overwhelming Force 451024 | 452333 also on enemies in a line in front (10 yd), sqrt(5/N) above 5 targets | simc overwhelming_force_t (aoe, reduced_aoe_targets) |
| Dragonfire Brew 383994 | 2 more breaths 387621, 1.5 s apart | simc breath_of_fire_t::execute |
| Empty Barrel 1265307 (Bring Me Another) | next Keg Smash tosses 1265133 at its target, spends the buff | simc keg_smash_t::execute |
| Face Palm 389942 EFFECT_2 | Tiger Palm brew cooldown reduction +0.5 s | DB2 |
| Blackout Combo 228563 EFFECT_2, Meditative Focus 1271105 EFFECT_2 | Keg Smash brew reduction +2 s +1 s, spends Blackout Combo | simc keg_smash_t::execute |
| Celestial Infusion 1241059 | absorbs EFFECT_1 30% of each hit up to its total (was 100%) | DB2 description |
| Gai Plin's Imperial Brew 383700 | Purifying Brew heals 25% of the cleared Stagger (383701) | simc purifying_brew_t |
| Vital Flame 1262659 | heals 50% of Fire/Nature damage done (1263408) | DB2 |
| Celestial Fortune 216519 | a heal on the monk, at its crit chance, heals 70% more (216521) | DB2 |
| High Tolerance 196737, Zen State 1241136 | Stagger rating +5%, +up to 15% by missing health | DB2 (proposed: applied to the rating as simc applies Zen State) |

SQL `2026_12_19_10_world_monk_brewmaster_talent_scripts.sql`: script names for 115181, 1241059, 1262659, 216519.
Boot: no monk script fails Validate(); the migration row reads RELEASED. `brewmaster.check` (each new mechanic seen
at least once on the first fix build, staged copies c/d): 7 PASS (Training of Niuzao 38 lines, Dragonfire Brew 132 hits,
Empty Barrel 43 tosses / 75 hits, Overwhelming Force 97).

## Next (still open, highest share first)

- Harmonic Surge 1270958 + Potential Energy 1271048 (10.7% of the reference's damage): Celestial Infusion grants 2 charges,
  Keg Smash 1; Tiger Palm spends all to deal 1271011 per charge (simc harmonic_surge_t).
- Aspect of Harmony 450508, Coalescence 450529, Purified Spirit 450867, Way of a Thousand Strikes 450965, Clarity of
  Purpose 451017, Mantra of Purity 451036 (Master of Harmony vitality pool, ~11%).
- Special Delivery 196730 (3.5%): proc 196734 is core but no hit of ours: check whether the bot drinks brews.
- Balanced Stratagem 450889 (buffs 451508/451514 are core modifiers; the trigger and per-cast spend are missing).
- Defence: Anvil and Stave 386937, Quick Sip 388505, Elixir of Determination 455139, Gift of the Ox 124502 / Spirit of the
  Ox 400629 (healing spheres), Elusive Footwork 387046, Tiger's Vigor, Chi Burst, Invoke Niuzao. Magic damage taken:
  the reference takes 0.715 of unmitigated magic before absorbs; ours is not measured per hit (no unmitigated amount
  in our telemetry for creature casters; the `DmgTaken` dmgcalc line is logged only for player casters).
- Movement/utility (Transcendence, Ring of Peace, Chi Transfer, Peace and Prosperity, Strength of Spirit, Vivacious
  Vivification): no damage or damage-taken effect.
