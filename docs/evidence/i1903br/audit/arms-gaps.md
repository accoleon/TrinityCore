# Arms (Slayer) against the +24 reference: mechanic gaps, ranked (item 1903)

Reference: Warrior-Arms 1 of Warcraft Logs `Rq8vjW6TXLaMwYPA#1` (raider.io 26582959), fight time 0-125 s (route pulls 1-10),
read offline from the Warcraft Logs cache (actor 4: 3627 damage events with the player's buffs on each, 1676 casts).
Ours: `$RUNTIME_ROOT/evidence/i1903bm/bots-events-final.sqlite.zst` runs 3 and 4 (20 +24 parties, warrior bots), built from
`bots` 0d42278f5161 / 6a3af9e8b5c6. Every Arms script below is the same at the `bots` tip (2a75699e3f2). The numbers
come from `abilities-arms.txt` plus the volley readers described under "Method".

## Build (reference)

Slayer hero tree (`talent-audit --stage 12825-...stage --bot Arms`): Slayer's Dominance, Imminent Demise, Reap the Storm,
Overwhelming Blades, Unrelenting Onslaught, Culling Cyclone, Unhinged, Deadly Focus, Violent Euphoria, Death Drive, Show No
Mercy, Opportunist, Relentless Pursuit, Slayer's Malice. Arms: Fervor of Battle, Collateral Damage, Broad Strokes, Tactical
Edge, Dreadnaught, Massacre, Bloodletting, Impale, Master of Warfare (rank 4), Mortal Wounds, Deep Wounds, Critical Thinking,
Sudden Death, Improved Execute, Executioner's Precision, Tactician, Strength of Arms, Sharpened Blades, Rend, Cleave, Avatar,
Bladestorm, Colossus Smash, War Machine, Anger Management, Fueled by Violence.
Gear: 5 pieces of the Jade Warlord set (head 271456, shoulder 271454, chest 271459, hands 271457, legs 271455: the 12.1 Arms
2pc 1296643 Concussive Slam and 4pc 1296644 Winding Up); Maze-roa, Warlord's Fury 268213 with Zul'jin's Guillotine Technique
270173 (Bite of Zul'jan 1291726: Perfected Guillotine 1306624 and Venomfang 1306635/1306639); Twisted Horror's Tendril 281215
(Void Eruption 1310209); Band of the Swarmcaller 281029 (Acidbrood Scourge 1310088); Band of the Amani Warlord 273792; runes
Unleashed Fire 1286970 and Lingering 1287663.

Reference play at 7+ targets (cast sequence 31-130 s): Cleave each time it is ready (every ~2.3-3 s under Bloodlust), Execute
on Sudden Death or under 35% health (Massacre), Overpower, Colossus Smash then Avatar then Bladestorm, Sweeping Strikes when it
drops (90% uptime with Broad Strokes). Mortal Strike is cast at 7+ targets almost only by Unhinged during Bladestorm (4-5 per
Bladestorm). No hand-cast Slam or Heroic Strike in packs: the Slam/Heroic Strike damage is the Fervor of Battle Slam that
follows each Cleave.

## Ranked fix list (damage per in-combat second at stake in the 7+-target seconds; ours 703k/s, reference 1.51M/s)

### 1. Slayer's Dominance does not roll per Cleave target — about 100-150k/s (Slayer's Strike, plus the Sudden Death chain behind it)

- **Reference:** 41 Slayer's Strike 445579 in 0-125 s = 24.1/min. 25 of the 41 land 523-544 ms after a Cleave cast; 25 of the
  27 Cleaves give one. 16 of 26 land on a target that is not the first one hit. Executioner 445584 88% uptime, Sudden Death
  52437 8.8 applications/min (Imminent Demise gives one per 3 Slayer's Strikes: 24.1/3 = 8.0).
- **Ours:** Slayer's Strike 11.7 per in-combat minute (all seconds), 1.0 hit each. At 7+ it is 11.0k/s against 52.4k/s.
- **Cause:** `spell_warr_slayers_dominance::CheckProc` (trinitycore `src/server/scripts/Spells/spell_warrior.cpp:3152-3167`)
  requires `target == actor->GetVictim()` and lets each non-triggered ability roll once, at 25%. SimulationCraft midnight
  (`sc_warrior.cpp` cleave_t: `proc_slayers_strike_per_target = true`; the roll at 1696-1703) has Cleave roll for **each target
  it hits**, with a pseudo-random chance (`prd::find_constant(25%) * ++attempts_since_last_proc`) and the 500 ms internal
  cooldown (DB2 SpellAuraOptions 444767 `ProcCategoryRecovery=500`). With 8-15 targets per Cleave nearly every Cleave procs.
- **Knock-on effects:** each Slayer's Strike adds an Executioner stack (Execute damage; Unrelenting Onslaught's 5 s Bladestorm cut
  and Overwhelmed stack per Executioner stack on each Sudden Death Execute). Every 3rd one grants Sudden Death (Imminent
  Demise), and **each Sudden Death Execute fires Reap the Storm at 100%** (444769 effects 1/2 = 100/100). The reference's Reap the
  Storm volleys follow an Execute cast by 790-836 ms in 22 of 26 cases. Ours: Reap 9.5 volleys/min against 15.3, Execute 9.7
  casts/min at 7+ against 18.9, Bladestorm 1.4 casts/min against 2.4 (51 casts in the full reference fight: one per 32 s on a
  90 s cooldown).
- **Fix (spell script):** in `spell_warr_slayers_dominance`, when the proc spell is Cleave 845, roll per damaged target (any
  target, not only the victim), cast Slayer's Strike on that target, and stop at the first success (the 500 ms proc cooldown).
  Keep the single victim roll for the other abilities. Optional: the pseudo-random counter that SimulationCraft uses.
- **Check:** a staged pack of 8+ around one Arms bot: Slayer's Strike per minute ≈ Cleave casts per minute (reference 25/27).
  Then telemetry for Sudden Death applications per minute (Imminent Demise share) and Reap the Storm volleys per Execute.

### 2. Rotation has no AoE order: Cleave sits behind Mortal Strike, Execute, Heroic Strike and Overpower — about 150-250k/s (Cleave 103k, Execute 67k, Overpower and Dreadnaught 130k, Rend 37k, Concussive Slam 15k at 7+)

- **Reference casts/min at 7+:** Execute 18.9, Cleave 18.9, Overpower 10.3, Bladestorm 3.4, Colossus Smash 2.6, Sweeping
  Strikes 1.7, Avatar 1.7; Mortal Strike 17.1 (Unhinged), Heroic Strike/Slam cast ~0.
- **Ours casts/min at 7+:** Cleave 9.2, Execute 9.7, Overpower 4.1, Heroic Strike 5.6, Mortal Strike 4.1, Slam 2.1, Colossus
  Smash 3.1, Bladestorm 2.6. Our Cleave covers 7.9 hits per cast against 12.5, but it is cast at half the rate. Rend 0.32,
  Dreadnaught 0.38 (0.45 waves per Overpower against 1.0) and Concussive Slam (from the Fervor of Battle Slam) follow
  Cleave and Overpower counts.
- **Our state:** `contrib/bots/rotations/native/71_arms.dsl` (trinitycore) is one single-target list. Cleave fires early only to
  refresh Rend (line 44); otherwise it is at line 60, after Mortal Strike (54-55), Execute (56), the Heroic Strike/Slam with
  Master of Warfare (57) and Overpower (58). Slam at Rage ≥ 50 (64) and Heroic Strike (57) spend GCDs and Rage the reference
  spends on Cleave. Execute's health gate is `target_hp_pct < 20` (lines 54-56), but Massacre 281001 makes Execute 281000 usable
  under 35% (281000 effect 2 = 35). Bladestorm is gated by `boss_reserve` (lines 53, 63) as a 90 s cooldown. Unrelenting
  Onslaught brings its real interval to about 32 s, and the reference uses it on every pack.
- **Fix (rotation DSL):** add a slayer AoE block ahead of the single-target rules when `target_enemies_within(8) >= 3`:
  Sweeping Strikes if down; Colossus Smash → Avatar → Bladestorm; Cleave when ready; Execute on Sudden Death (or with 2 Sudden
  Death stacks first); Overpower; Mortal Strike only when nothing above is ready; no hand-cast Slam/Heroic Strike in AoE. Change
  the execute phase to 35 with Massacre (`knows(281001)`). Drop `boss_reserve` from Bladestorm when Unrelenting Onslaught
  444780 is known. Source for the order: the reference cast sequence above, and SimulationCraft's `slayer_aoe` list (fetch
  `ActionPriorityLists/default/warrior_arms.simc` via `tools/research/research`; it is not in the local simc cache).
- **Check:** at 7+ targets, Cleave ≥ 15 casts/min, Heroic Strike + Slam casts < 1/min, Execute ≈ Cleave. The damage share of
  Cleave + Reap the Storm + Dreadnaught ≥ 40% (reference 43%).

### 3. Reap the Storm never fires from Cleave — 30-60k/s (scales with item 2's Cleave rate)

- **DB2:** 444775 "When Cleave hits $s2 (3) or more targets you have a $s3 (20)% chance to unleash a flurry of steel …",
  ProcCategoryRecovery 500 ms. SimulationCraft cleave_t (3715-3721) uses the same rule, plus the `reap_the_storm_icd` it shares
  with the Imminent Demise trigger.
- **Reference:** 3 of the 26 Reap volleys (42.68, 57.80, 78.10 s) follow a Cleave by 400-442 ms with no Execute before them;
  3/27 Cleaves ≈ 11-20%.
- **Ours:** the only cast of 446005 is in `spell_warr_sudden_death_spent::HandleProc` (spell_warrior.cpp:3241-3253). Cleave has
  `spell_warr_fervor_of_battle` and `spell_warr_rend_bleed` and nothing for Reap the Storm. Neither path has the 500 ms
  internal cooldown.
- **Fix (spell script):** in Cleave's AfterCast (beside `spell_warr_fervor_of_battle`, :3713-3763), count the targets hit. At 3+
  with Reap the Storm 444775 known, roll effect 2 (20) and cast 446005 at full effect. Gate both triggers with one 500 ms
  cooldown.
- **Check:** in a staged 5+ pack, Reap volleys not preceded by an Execute ≈ 0.2 × Cleaves hitting 3+ targets.

### 4. Cleave cone coverage (facing and position) — ~20k/s

- Reference Cleave hits 0.95 of the targets its own radius-8 Reap/Bladestorm hits within 1.5 s (19 pairs: 11/11, 17/17,
  16/18 …). Ours: 2.25 of 2.61 overall, and 6.2 of 7.9 in the seconds with 7+ targets (0.78).
- Cleave 845 is `TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY` with ConeDegrees 102 and radius 8 (DB2 SpellTargetRestrictions). The
  bot faces its victim from the melee side (`facing|melee_side_facing`) and does not turn toward the middle of the pack.
- **Fix (framework):** before Cleave at 3+ targets, face the centroid of the enemies within 8 yd, or stand on the pack's tank
  side.
- **Check:** Cleave hits / radius-8 hits ≥ 0.9 in 7+ seconds.

### 5. GCD rate and haste in packs — check, not yet a defect

- The reference spends a GCD every ~0.75 s under Bloodlust (Bloodlust 2825 is on the reference's first damage event) and ~1.1 s
  after. Its Bladestorm strikes are 470 ms apart (8 strikes, ≈ 1.6× haste), 333 ms with two Imminent Demise stacks. Ours
  are 720-800 ms (≈ 1.37×). Strike count per cast is equal, so the per-cast damage matches. The difference is time freed for
  Cleave and Execute.
- **Check:** in the 7+ seconds, the bots' Bloodlust and Violent Euphoria 1270731 uptime, and casts per minute (ours ≈ 48
  including Pummel and Die by the Sword, reference ≈ 61 GCD casts). Needs an aura event in telemetry. Our telemetry has none
  for the warrior (no `aura` feature rows), so Sweeping Strikes, Sudden Death, Executioner and Collateral Damage uptimes cannot be
  compared yet (item 7).

### 6. Perfected Guillotine second target — ~10-20k/s

- Reference: 11 volleys, exactly 2 hits each, 159k/hit at 7+. Ours: 1149 hits in 1137 volleys (1.01 hits/volley), 100k/hit at
  7+. The volley rate (8.8/min against 6.5) is fine.
- `spell_item_perfected_guillotine` (`src/server/scripts/Spells/spell_item.cpp:5737`) relies on DB2 EffectChainTargets=2 for the
  ricochet. The chain rarely finds its second target. Likely cause: the chain jump search (radius or line of sight) from a
  target the axe reaches as a missile.
- **Fix (spell script):** pick the second nearby enemy explicitly (nearest alive within 8 yd of the first target), or check
  the chain radius TrinityCore uses for 1306624.
- **Check:** hits per Perfected Guillotine volley ≈ 2 whenever 2+ enemies are within 8 yd.

### 7. Telemetry: aura events for the Arms buffs (framework) — enables the remaining checks

No aura rows exist for the warrior in `bots-events-final`. Add apply/remove/stack events for Sweeping Strikes 260708, Sudden
Death 52437, Executioner 445584, Collateral Damage 334783, Imminent Demise 445606, Master of Warfare 1269391, Winding Up
1300670, Avatar 107574, Bladestorm 446035, Violent Euphoria 1270731 and Bloodlust 2825. Compare them with the reference's
uptimes (`wcl-ref` player_buffs: 90.4 / 30.4 / 88.0 / 60.6 / 76.9 / 24.3 / 62.3 / 27.9 / 13.5 / 24.8 / 7.3 %).

## Checked and implemented as retail (no fix)

| mechanic | evidence | our code |
|---|---|---|
| Bladestorm 446035 strike count | reference 8 strikes, 10 with Imminent Demise stacks (13-16 targets each, 118-155 hits per cast); ours 8-12 strikes per cast. The 25 against 132 hits per cast is pack size (2-4 targets per strike against 13-16) | spell_warrior.cpp:3431-3463 (Imminent Demise extra strikes) |
| Unhinged 386628 | reference 4-5 Mortal Strikes inside each Bladestorm (every 2 strikes) | :3466-3550 |
| Unrelenting Onslaught 444780 | Bladestorm and charge cooldown cut 5 s per Executioner stack on each Sudden Death Execute; Overwhelmed stacks | :3255-3283 |
| Imminent Demise → Reap the Storm | reference Reap 790-836 ms after Execute in 22/26 volleys; ours fires 446005 on each Sudden Death spent | :3241-3253 (no 500 ms cooldown, see item 3) |
| Overwhelming Blades 444772 | Bladestorm strikes and Reap the Storm apply Overwhelmed | :3606-3630 |
| Violent Euphoria 1270717 | 15% haste after Bladestorm | :3576-3604 |
| Dreadnaught 262150 / 315961 | reference: one wave per Overpower target (2 with Sweeping Strikes), 10 yd × 5 yd line, ~530 ms travel, the source target excluded and the other Overpower target hit (verified: OP target hit 0 times by its own wave, 2 by the other's) | :3785-3830; rate gap is Overpower casts (item 2) |
| Concussive Slam 1300660 (2pc) | one volley per Slam/Heroic Strike in both; 0.74 at 7+ | :2787-2835 |
| Winding Up 1300670 (4pc) | spell_proc row for Mortal Strike and Overpower | `2026_12_09_29_world_class_set_12_1_paladin_warrior.sql` |
| Fervor of Battle 202316 | reference: a Slam (or Heroic Strike with Master of Warfare) on the primary target after each Cleave (29 Slam/Heroic Strike volleys for 27 Cleaves) | :3713-3780 |
| Cleave → Rend 388539 | reference Rend on every pack target (4 per 1 s volley); ours from Cleave through `spell_warr_rend_bleed`; rate gap = Cleave casts | :3074-3140 |
| Sweeping Strikes 260708 (12 stacks), Broad Strokes 1261049 (+6 on Colossus Smash), Tactical Edge 1261051 (Sudden Death on Colossus Smash), Collateral Damage 334779 | reference Sweeping Strikes 90.4% uptime from 3.1 applications/min | :3832-3975, :618-680; uptime unmeasured (item 7) |
| Colossus Smash 167105 / Master of Warfare 1269307 / Heroic Might 1292058 | Colossus Smash hits every target (11.7 per cast reference, 9.5 ours at 7+) | :618-680, :3638-3670 |
| Sudden Death 52437 consumption | spell_proc 52437 `PROC_ATTR_REQ_SPELLMOD` with effects masked to Execute (0x20000000), so Mortal Strike or Colossus Smash do not spend it | TDB spell_proc row |
| hasted cooldowns (Mortal Strike, Cleave, Execute) | 137047 effect 0 MOD_COOLDOWN_BY_HASTE_REGEN mask 0x40000 matches all three | core `SpellHistory.cpp:426` |
| Deadly Focus 1270718 | duration modifier by spell label 5931, which Executioner 445584 carries (DB2 SpellLabel). The talent audit's "matches no spell" is a false positive because the label is on the buff, not a player spell. Verify once item 7 logs Executioner's duration (18 s expected) | core spell modifiers |
| trinkets and embellishments | volley rates match: Venomfang Burst 10.9 against 14.1/min, Void Eruption 8.1 against 7.7, Acidbrood Scourge 6.2 against 4.7, runes ≥ reference; the hits per volley differ only by pack size | spell_item.cpp |

## Method (readers, all offline)

- Reference: the cache pages named in `audit24.py`, actor 4. Volleys are one ability's damage events ≤ 150 ms apart. The cast
  before an event is taken from the Casts page. Buffs are read from each damage event's `buffs` field.
- Ours: run 3 and 4 `damage/done` and `rotation/cast_verified` rows of the class-1 bots, with the same volley rule.
  Cleave coverage compares a Cleave volley's distinct targets with the largest Reap the Storm/Bladestorm volley within
  ±1.5 s.
- Not measured: our Sudden Death, Executioner, Sweeping Strikes and Collateral Damage uptimes (no aura telemetry), our haste.
  It is also unexplained why ~half of our Reap the Storm volleys have no Execute damage within the 1 s before them. The only
  446005 cast is on Sudden Death spent, so a Sudden Death Execute may be logged late or without a damage row (a parry or dodge).
  A slice with `Logger.spells.warrior=1` (the `Unrelenting Onslaught` and `Arms 12.1 2pc` debug lines) answers it.
