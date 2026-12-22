## Answer

I could not settle every number. The Outlaw spec aura, Double Trouble, Triple Threat and Between the Eyes values come from Wowhead's spell pages. I found no Outlaw damage hotfix from Nov 2026. Two of the values you asked about are unsettled: the Adrenaline Rush effect 4 value, and whether Tricks of the Trade 59628 gives the rogue +15% damage. No source I read gave SimC line numbers for `sc_rogue.cpp`, because the fetch tool does not return them.

- **Spec aura 137036, Sinister Strike:** effect 1 is +51% direct damage. Its spell list includes Sinister Strike (1752 and 193315). Effect 2 is +51% periodic damage for the same list.
- **Spec aura 137036, Instant Poison:** effect 7 is +70% direct damage. Its list includes Instant Poison (315584, 315585, 394326) and the other poisons. Effect 8 is +50% for Echoing Reprimand variants, Supercharge, Unseen Blade and the Fatebound Coin (Tails) damage.
- **Roll the Bones buffs:** both Double Trouble 1214934 and Triple Threat 1214935 give +15% damage to Sinister Strike and Ambush through effect 3. Effect 2 adds 1 to a value on the same spells.
  - The 30% you saw on Triple Threat is effect 4. It modifies Restless Blades (79096) effect 1, so it is not a damage bonus.
  - Whether the two buffs stack in SimC is not settled. SimC lists both as direct-damage buffs.
- **Between the Eyes 315341:** effect 2 is +4% damage and effect 3 is +4% periodic damage. Both cover Sinister Strike, Ambush, Eviscerate and about 90 other spells. Effect 4 is +50% to the Summarily Dispatched value (381990).
- **Tricks of the Trade 59628:** it is a 6-second buff, so it is not permanent. Effect 0 is the dummy aura, base 15, misc 127, and the page showed no tooltip text. SimC's talent struct marks `tricks_of_the_trade` as "No implementation", so SimC applies no damage from it to the rogue.
- **Adrenaline Rush effect 4:** SimC applies it as the Menacing Rush multiplier, `1.0 + adrenaline_rush->effectN(4).percent()`, and only when the Menacing Rush talent is taken. The effect's numeric value was not retrieved.
- **Hotfixes:** I found no hotfix after build 69497 that changes Outlaw damage. A Blizzard forum hotfix post from July 28 lists "Outlaw damage increased 9%". The year was not shown, and it is not a November change.

## Findings

- **`sc_rogue.cpp` source:** the fetch returned about 80% of the file verbatim (0–219,700 and 279,786–399,465 of 455,238 characters). The rest is summary only. All SimC items below come from https://raw.githubusercontent.com/simulationcraft/simc/midnight/engine/class_modules/sc_rogue.cpp, without line numbers.
- **Spec aura lookup:** `spec.outlaw_rogue = find_specialization_spell( "Outlaw Rogue" );` is the only reference. SimC finds the spec aura by name, so 137036 never appears as a number.
  - The effect 1 and effect 7 percentages are therefore applied by SimC's generic spell-data modifier handling, not by hardcoded code.
  - I read no explicit use of `spec.outlaw_rogue` in a damage multiplier.
- **`sinister_strike_t`:**
  - It has no `composite_da_multiplier` or `affected_by` of its own. Its `execute()` calls `trigger_unseen_blade`, `trigger_opportunity( execute_state, extra_attack )` and `p()->buffs.mid2_outlaw_4pc->trigger();`.
- **`instant_poison_t`:**
  - It is `rogue_poison_t( name, p, p->spell.instant_poison, true )`, with `impact_action = p->get_background_action<instant_poison_dd_t>( "instant_poison", p->spell.instant_poison->effectN( 1 ).trigger() );`.
  - `rogue_poison_t` adds no damage multiplier. Its `proc_chance()` adds `p()->buffs.envenom->stack_value()`, which affects proc rate only.
- **Shared multiplier, `rogue_action_t::composite_da_multiplier`:** it does `m *= combo_point_da_multiplier( state );` and then loops over `direct_damage_buffs`.
  - That list includes Between the Eyes, Double Trouble, Triple Threat, Jackpot, Flawless Form, Zero In, and the mid1/mid3 Outlaw 4pc buffs. Their percentages come from spell data.
  - Menacing Rush: `m *= 1.0 + p()->talent.outlaw.adrenaline_rush->effectN( 4 ).percent();` while Adrenaline Rush is up, and effect 5 for the label modifier.
  - Summarily Dispatched: `m *= 1.0 + ( summarily_dispatched->effectN( 2 ).percent() * ( 1.0 + ( buffs.between_the_eyes->check() > 0 ) * spec.between_the_eyes->effectN( 4 ).percent() ) );`
  - Delivered Doom: `m *= 1.0 + delivered_doom->effectN( 1 ).percent();` when combo points meet `effectN( 2 ).base_value()`.
- **Roll the Bones ids in code:** `spec.double_trouble = ... find_spell( 1214934 )`, `spec.triple_threat = ... find_spell( 1214935 )`, `spec.jackpot = ... find_spell( 1214937 )`.
- **Adrenaline Rush buff:** it is a plain `buffs::rogue_buff_t`. Effect 3 gates the GCD reduction (`t -= ( 200_ms * reduction_multiplier );`). Effect 8 shortens the Killing Spree tick.
- **Opportunity:** `pistol_shot_t::action_multiplier()` does `m *= 1.0 + p()->buffs.opportunity->value();`. It does not touch Sinister Strike.
- **Tricks of the Trade in code:** `player_talent_t tricks_of_the_trade;      // No implementation`.
- **Flawless Form:** `blade_flurry_instant_attack_t` applies `m *= 1.0 + flawless_form_buff->effectN( 3 ).percent();` only when `nimble_flurry` is talented and Flawless Form is up.
- **Unseen Blade and Surprising Strikes:** `trigger_unseen_blade` has no multiplier. Surprising Strikes is a crit-damage multiplier gated on the Fazed debuff.
- **Spec aura values:** https://www.wowhead.com/spell=137036/outlaw-rogue
  - Effects 1 and 2 are 51%. Effects 3 and 4 are 51% pet damage. Effect 5 is 415% auto-attack.
  - Effect 7 is 70% on the poisons. Effect 8 is 50% on the Echoing Reprimand, Supercharge, Unseen Blade and Coin (Tails) list.
- **Roll the Bones buffs:**
  - Double Trouble: https://www.wowhead.com/spell=1214934. The buff lasts 30 s. Effect 1 is Opportunity +20, effect 2 is +1 and effect 3 is +15%.
  - Triple Threat: https://www.wowhead.com/spell=1214935. Effects 1–3 match Double Trouble, and effect 4 is +30% on Restless Blades.
- **Between the Eyes:** https://www.wowhead.com/spell=315341/between-the-eyes. It has a 45 s cooldown, a 2 s duration and a damage coefficient of 0.751 attack power. Effect 2 is 4%, effect 3 is 4% and effect 4 is 50%.
- **Tricks of the Trade page:** https://www.wowhead.com/spell=59628/tricks-of-the-trade. It shows a 6 s buff with an Apply Aura: Dummy (127) effect, value 15 and PVP multiplier 1.
- **SimC commit history:** https://github.com/simulationcraft/simc/commits/midnight/engine/class_modules/sc_rogue.cpp. The messages for Dec 12–19 give no values (commit bodies were not read).
  - `75d9aed` "[Outlaw] Adjust Between the Eyes Buff Behavior" (Dec 19)
  - `b75ddba` "[Outlaw] Edit base RTB chances and Sleight of Hand behavior" (Dec 14)
  - `9fb02d3` "[Outlaw] Add 12.2 changes and tier" (Dec 13)
  - `920d7ab` "Blade Flurry's instant hit does not proc Main Gauche" (Dec 12)
- **Code comments:** none in the read text mentions build 69497 or an Outlaw damage hotfix.
  - `2026-12-14 -- Between the Eyes: Testing shows Gravedigger stacks are applied pre-damage and are self-affecting`.
  - `2026-07-15 -- As of 12.1, Supercharging Killing Spree beyond maximum CPs increases the damage by 15% per excess combo point`.
  - `2026-05-04 -- No longer stacks with number of Fazed stacks as of hotfix`.
- **Hotfix search:** https://us.forums.blizzard.com/en/wow/t/2296045/221 (July 28 Midnight hotfixes, "Outlaw damage increased 9%", year not shown). I read only the search snippet, not the thread. The 2026 Outlaw hotfix and tuning pages that came up are:
  - https://us.forums.blizzard.com/en/wow/t/outlaw-upcoming-tuning/2302295
  - https://us.forums.blizzard.com/en/wow/t/outlaw-rogue-changes/2318193
  - https://www.wowhead.com/news/381105
- **Icy Veins:** https://www.icy-veins.com/combat-rogue-pve-guide says there were no direct Outlaw changes in 12.0.7.
- **Earlier run:** `/home/accoleon/wowmidnight-runtime/research/20261220T031432Z-world-of-warcraft-midnight-patch-12-0-12/findings.md` covers Outlaw priorities and resets, not damage multipliers. The new details here do not conflict with it.

## Open questions

- The Adrenaline Rush effect 4 value is not read. `dev-tools/wowdb2/bin/wowdb2` on spell 13750 would settle it.
- Spell data for Tricks of the Trade is not read beyond the dummy aura, and there is no tooltip text. Whether any Midnight change gives the rogue +15% damage is unknown. SimC marks the talent "No implementation".
- The Between the Eyes and Coup de Grace struct bodies, and the `create_buffs` damage-buff values, were not read verbatim. They sit in the unread character ranges. Without them I cannot say how SimC scales the 4% by combo points or duration.
- It is not settled whether Wowhead's 4% on Between the Eyes (effect 2) is the live value or a PTR value. The page header showed Live, PTR 12.1.7 and PTR 12.2.0 tabs, and I did not check which was shown.
- I found no November 2026 Outlaw damage hotfix. I read the Blizzard forum hotfix threads only as search snippets, and the Wowhead blue tracker not at all. The "9%" July 28 hotfix has no confirmed year.
- Commit `75d9aed` (Dec 19, 2026) is newer than build 69497. Its diff was not read, so I do not know whether it changes damage values.
- Whether Instant Poison also gets effect 1 (51%) was not checked. The Wowhead extract says it is absent from effect 1's list and present in effect 7 (70%).
