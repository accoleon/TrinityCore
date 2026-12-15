## Answer

I could not find coefficients, cast times, charges or recharge in the simc code. simc reads them from spell data, so only the DB2 holds them (`dev-tools/wowdb2/bin/wowdb2`). I couldn't query it because Bash was denied. The summaries below come from a small model reading `sc_death_knight.cpp` in 100k-character chunks, so most quotes are paraphrased or short fragments, and I did not see line numbers.

1. **Lord of the Dead (1292072):**
   - It is a conditional spell lookup, and the pet is a "magus". There is no proc chance.
   - The summon runs when a magus arises and the count of active magi reaches `lord_of_the_dead->effectN(5).base_value()`. That event dismisses the oldest magi, sums their remaining durations into `lotd_magus_dur`, and calls `pet_summon.lord_of_the_dead->execute()`.
   - The pet gets `magus_dur = lotd_magus_dur` and a damage multiplier of `1 + 0.01 × magus_dur` seconds.
   - The pet's attack power comes from the owner's attack power at 0.7.
   - Necrotic Bolt (1297086) is only looked up when the Unholy 2-piece from the Midnight set (MID2 B2) is active. With the MID2 B4 bonus, its damage is multiplied by `1 + effectN(1)` at or below `effectN(3)` target health.
2. **Putrefy:**
   - Its single-target spell is 1277016. The simc action list casts it with `putrefy,if=buff.dark_transformation.up`.
   - It consumes one charge. With Putrid Echoes and more than one charge, it summons a second ghoul and restarts the cooldown.
   - Harbinger of Doom reduces the cooldown on the Festering Strike ghoul summon.
   - The pet's claw costs 40 energy and has a 1.5 s global cooldown.
   - The lesser ghoul gets 0.180431625 attack power from the owner's attack power. Unholy Armaments scales this by `effectN(5)`.
   - The ghoul's `putrefy_ghoul` event runs after the travel time, plus 0 to 100 ms. It rolls `lord_of_the_dead->effectN(1).percent()` to summon a magus, casts `putrefy_st`, then dismisses the ghoul.
3. **Lesser Ghoul stacks:**
   - `festering_base_t::execute()` triggers `buffs.lesser_ghoul_ready` with `rng().range(min_ghouls, max_ghouls)` stacks. In the action list, Festering Strike is cast while `lesser_ghoul_ready.stack<3`.
   - Scourge Strike consumes one stack via `lesser_ghoul_ready->consume(this, 1)` and then runs `summon_ghoul->execute()`.
   - The action list casts Scourge Strike when `lesser_ghoul_ready.stack>=1`.
   - Soul Reaper consumes up to `effectN(3)` stacks and summons one ghoul per stack consumed.
4. **Dread Plague (1240996) and Virulent Plague (191587):**
   - Both are conditional lookups on the Outbreak talent. Both are background actions that never miss, and their ticks are not hasted.
   - Dread Plague can trigger Sudden Doom through a pseudo-random roll.
   - With Superstrain it has an energize roll of `effectN(2)/10` and an erupt of `effectN(2).percent()` of the damage.
   - Scourge Strike applies Virulent Plague on impact.
   - I found no hard-coded coefficient for either.
5. **Soul Reaper (343294):**
   - `target_ready()` is `tar->health_percentage() > data().effectN(2).base_value() && !p()->buffs.reaping->check()`.
   - A target above that threshold is rejected unless the Reaping buff is up.
   - No aura state on the target is required. The threshold value is not in the simc code. You asked about 35%, which I could not confirm.
   - The Unholy 4-piece from the third Midnight set (MID3 B4) pulses on each Soul Reaper debuff tick. The MID3 B2 bonus makes the Soul Reaper ghoul putrefy instantly.

## Findings

All claims below come from the `midnight` branch of simc: [sc_death_knight.cpp](https://raw.githubusercontent.com/simulationcraft/simc/midnight/engine/class_modules/sc_death_knight.cpp) and [deathknight_unholy.simc](https://raw.githubusercontent.com/simulationcraft/simc/midnight/ActionPriorityLists/default/deathknight_unholy.simc).

- `spell.summon_lotd = conditional_spell_lookup( talent.unholy.lord_of_the_dead.ok(), 1292072 );`
- `pet_spell.lotd_necrotic_bolt = conditional_spell_lookup( sets->has_set_bonus( DEATH_KNIGHT_UNHOLY, MID2, B2 ), 1297086 );`
- `magus_pet_t::arise()` sets `dk()->lotd_magus_dur = total_dur;` and calls `dk()->pet_summon.lord_of_the_dead->execute();`.
- `summon_lotd_t::execute()` calls `p()->pets.lord_of_the_dead.spawn();` and sets `active_pet_max_remains()->magus_dur = p()->lotd_magus_dur;`.
- `lord_of_the_dead_pet_t` has `owner_coeff.ap_from_ap = 0.7;` and `1.0 + ( 0.01 * magus_dur.total_seconds() )`. The excerpt showed no cast-time or haste code.
- `magi_necrotic_bolt_t::composite_da_multiplier` has `m *= 1.0 + dk()->sets->set( DEATH_KNIGHT_UNHOLY, MID2, B4 )->effectN( 1 ).percent();`.
- The Magus of the Dead duration is `lord_of_the_dead->effectN( 2 ).time_value()`.
- `spell.putrefy_st = conditional_spell_lookup( talent.unholy.putrefy.ok(), 1277016 );`
- `putrefy_t::execute()`: `auto n_charges = std::floor( cooldown->charges_fractional() );` then `if ( p()->talent.unholy.putrid_echoes.ok() && n_charges > 1 )`.
- `p()->cooldown.putrefy->adjust( -p()->talent.unholy.harbinger_of_doom->effectN( 3 ).time_value(), false );`
- Lesser ghoul claw: energy cost 40 and `trigger_gcd = 1.5_s`. A code comment says the spell data lists 0 cost and no GCD.
- `p()->buffs.lesser_ghoul_ready->trigger( count );` follows `int count = rng().range( min_ghouls, max_ghouls );`.
- `int stacks = std::min( as<int>( data().effectN( 3 ).base_value() ), p()->buffs.lesser_ghoul_ready->check() );`
- `p()->buffs.lesser_ghoul_ready->consume( this, 1 );` is followed by `summon_ghoul->execute();`.
- `spell.dread_plague = conditional_spell_lookup( talent.unholy.outbreak.ok(), 1240996 );`
- `spell.virulent_plague = conditional_spell_lookup( talent.unholy.outbreak.ok(), 191587 );`
- `p()->background_actions.virulent_plague->execute_on_target( state->target );` runs on Scourge Strike impact.
- `death_knight_disease_t` constructor: `background = true; may_miss = hasted_ticks = false;`
- `if ( tar->health_percentage() > data().effectN( 2 ).base_value() && !p()->buffs.reaping->check() )` is in `soul_reaper_t::target_ready()`.
- `if ( p()->sets->has_set_bonus( DEATH_KNIGHT_UNHOLY, MID3, B4 ) )` precedes `p()->background_actions.soul_reaper_pulse->execute_on_target( td.target );` in the debuff tick callback.
- Soul Reaper action list lines:
  - `actions.single_target+=/soul_reaper,target_if=min:health.pct,if=buff.dark_transformation.up&...`
  - `actions.aoe+=/soul_reaper,target_if=is_boss,if=buff.dark_transformation.up&cooldown.dark_transformation.remains<38|...`
- Putrefy action list lines:
  - `actions.single_target+=/putrefy,if=buff.dark_transformation.up&runic_power.deficit>10`
  - `actions.aoe+=/putrefy,if=buff.dark_transformation.up|charges=max_charges`
- Lesser ghoul action list lines:
  - `actions.single_target+=/scourge_strike,if=buff.lesser_ghoul_ready.stack>=1`
  - `actions.aoe+=/festering_strike,target_if=min:health.pct,if=buff.lesser_ghoul_ready.stack<3`
- Several `rg` hits for these spell ids were in the repo's cached Warcraft Logs JSON, for example `docs/reference/wcl/3421-raid-finder-twin-fangs.json`. I did not read those.

## Open questions

- **Coefficients, cast times, charges and recharge:** The numbers for Necrotic Bolt, the Putrefy strike 1277016 and explosion 390220, Dread Plague and Virulent Plague are in the DB2 only. Run `wowdb2` on those ids.
- **Lord of the Dead trigger:** I did not see why the magus count reaches `effectN(5)` in practice. That depends on which spells summon magi.
- **Haste scaling:** Whether the pet's haste or owner scaling applies to Necrotic Bolt is unknown. The excerpt showed none.
- **Soul Reaper threshold:** The `effectN(2)` value is not in the simc code. Confirm it, and 35%, in the DB2.
- **Missing code:** The sources did not show the `putrefy_st` and explosion actions (390220), the `soul_reaper_pulse` action, or the `festering_base_t` min and max ghoul counts. Some quotes are fragments, so verify them in the file before relying on the exact text.
