# Feral: reference build against our core and rotation, ranked by damage per second at 7+ targets (item 1903)

Reference: Warcraft Logs `Rq8vjW6TXLaMwYPA#1` player 2 (raider.io 26582959), fight time 0-125 s, read from the cache
(`playerDetails` 337baf24..., DamageDone pages 979b4312... / 0526fd06..., Casts e7847e9c...). Ours: `i1903bm` runs 3-4
(`$RUNTIME_ROOT/evidence/i1903bm/bots-events-final.sqlite.zst`), the 20 +24 parties of `abilities-feral.txt`. Code: the
`bots` branch at 2a75699e3f2 (`src/server/scripts/Spells/spell_druid.cpp`, `contrib/bots/rotations/native/103_feral.dsl`).
SimulationCraft: `$RUNTIME_ROOT/cache/i1903q-simc/sc_druid.cpp` (midnight branch) and
`ActionPriorityLists/default/druid_feral.simc` (midnight). Talent audit: `tools/talent-audit/talent-audit --wcl
Rq8vjW6TXLaMwYPA#1 --bot feral`.

## Build and gear: our bot is the reference character

The staged bot (`stacks/active/i1903b*/stage/den-key24-*.stage`, `Tuflashor*`, Tauren) carries the reference's talent
string and every equipped item with its bonus ids, enchants and gems: 5 pieces of set 2057 (2pc 1296605 Halazzi's Fury,
4pc 1296606 Incarnation +10 s), Voracious Heart of Ula'tek 270175, Twisted Horror's Tendril 281215, Band of the
Swarmcaller 281029, the two crafted pieces (Silvermoon Agent's Deflectors, Adherent's Silken Shroud: Arcanoweave Insight
1229746), Rite of the Hash'ey 8689 on the weapon. Hero tree Druid of the Claw (Ravage, Dreadful Wound, Aggravate Wounds,
Claw Rampage, Killing Strikes, Bestial Strength, Exacerbating Wounds, Twin Claw, Limb from Limb); Incarnation: Avatar of
Ashamane with Berserk: Heart of the Lion; Primal Wrath, Rampant Ferocity, Frantic Frenzy, Unseen Predator 1/2/3,
Double-Clawed Rake, Apex Predator's Craving, Sabertooth, Blood Spattered, Taste for Blood, Tiger's Tenacity, Frantic
Momentum 2/2, Sudden Ambush, Pouncing Strikes, Moment of Clarity, Circle of Life and Death, Rip and Tear.

Not in the stage: the weapon oil (Thalassian Phoenix Oil, temporary enchant 8052), Flask of the Magisters 1235108 and the
Void-Touched augment rune 1264426 (both 100% uptime on the reference), Warding Incense 1271545 (the guide's boon). Race:
ours Tauren, so Shadowmeld 58984 (the reference casts it 0.6/min for a stealth Rake) is not available.

## Per-hit damage matches; the gap is targets, finisher cadence and casts per minute

Non-critical hits, reference median against our lower mode (our telemetry has no crit flag): Rip 22.8k / 20.4k, Tear
12.9k / 13.1k, Dreadful Wound 19.8k / 19.8k, Rake bleed 18.3k / 18.3k, Primal Wrath 31.6k / 30.5k, Frantic Frenzy strike
5.4k / 5.0k. The mechanics apply correctly per target: each Ravage target gets Dreadful Wound (ours 1402 of 1528 Ravage
hits tick within 2.6 s, the misses are deaths), each Primal Wrath target gets Rip (of 323 targets of our 7+-target
Primal Wraths, 213 tick within 5 s and 106 die within 5 s), tick periods agree (Tear 1.6 s, Dreadful Wound 2.0 s, Rake
1.6-2.0 s). Ferocious Bite per hit (154k / 122k) is Blood Spattered (+8% per enemy with the druid's Rip, up to 6) on
fewer ripped enemies; Rampant Ferocity per hit is higher on ours (43k / 34k, see 5).

What differs, 7+-target seconds (`abilities-feral.txt` third table):

| | reference | ours |
|---|---|---|
| Ferocious Bite + Ravage casts per minute | 15.8 + 8.3 = 24.1 | 4.6 + 4.6 = 9.2 |
| Primal Wrath casts per minute | 7.5 | 13.1 |
| all casts on the global cooldown per minute | ~60 | 43 |
| Rake casts per minute / targets with Rake | 10.8 / 20 targets in 125 s | 7.4 / the victim and bosses |
| Ravage hits per cast / Swipe hits per cast | 12.3 / 12.6 | 6.9 / 9.7 |
| Dreadful Wound run on one enemy (median) | 42 s | 8 s |
| Rip tick period | 0.8-0.9 s (Bloodlust 41% of 0-125 s, Frantic Momentum 85%) | 1.1-1.3 s |

## Ranked fixes (damage per second at stake at 7+ targets; ours 649k/s, the reference 1.94M/s)

### 1. Pack size: route pulls not chained into one pack - bot framework (outside the spec) - most of 1.25M/s
Reference: 11.0 distinct targets per active second, Primal Wrath 11.1 / Ravage 11.5 / Swipe 10.3 / Rampant Ferocity 12.1
targets per cast over all seconds; ours 2.1 distinct targets, 2.8 / 1.9 / 2.5 / 1.0. Every Feral term scales with
targets (Rip and Dreadful Wound per enemy, Rampant Ferocity, Blood Spattered, Unseen Swipe needs more than 3 enemies around
the target, else Unseen Slash). No spec change recovers this; it is the route controller (`summary.md`, "how many targets
are hit at once"). Check: `bands.py` distinct targets per active second.

### 2. Too few Ferocious Bites in packs: Primal Wrath recast on every enemy without Rip - rotation DSL - ~120k/s
Reference: Primal Wrath every 8.0 s (median gap between 5+-target casts), 71% of its targets already carry the druid's
Rip; ours every 4.2 s, 39% already ripped. Ours spends 13.1 finishers a minute on Primal Wrath against 7.5, so bites run
at 9.2/min against 24.1. Each missing bite takes Rampant Ferocity (230k/s lost), Ravage and its Dreadful Wound (70k +
165k), Unseen Predator's chance (15% per combo point: Unseen Swipe 55k), Sabertooth on the target and the Unseen
Predator's Craving 1263939 uptime (15% damage done, the curve value of rank 2; 93% uptime on the reference).
Ours: `103_feral.dsl:52` - `enemy_without_my_aura(1079, 8)` makes any newcomer or straggler without Rip trigger a
5-point Primal Wrath. In our trickling packs that holds most of the time, and a third of those Rips land on enemies that
die within 5 s. SimulationCraft's `aoe_finisher` (`primal_wrath,target_if=min:remains,if=...dot.primal_wrath.remains<6.5&!buff.bs_inc.up|dot.primal_wrath.refreshable`)
assumes the whole pack arrives at once. The reference's behaviour is one Primal Wrath per ~8 s, bites in between.
Fix (proposed): gate Primal Wrath on the victim's or a boss's Rip under 6.5 s (outside Incarnation; pandemic 30% inside
it, as SimulationCraft) or on 3 or more enemies within 8 yd without the druid's Rip, so one new enemy does not spend the
combo points. Leave the bite at `power(3) >= 50` (`:58`). Check offline: compile with `compile_dsl.py --migration`. In a
run, Primal Wrath casts per minute in 7+-target seconds should be near 7.5, and bites plus Ravage above 15 (`audit24.py`).

### 3. Casts per minute: 43 against ~60 - bot framework (movement) and party Bloodlust - up to ~250k/s
Reference: 84 casts on the global cooldown in its 96 in-combat seconds over 0-125 s (Swipe 26, Ferocious Bite 19, Rake
17, Primal Wrath 11, Ravage 11), about one per second. Ours: 17% of the gaps between consecutive casts are 1.75 s or
more. Energy is not the limit: our casts start at a median 63-86 Energy, the 90th percentile at the cap of 120. So the bot
is not casting while it has the resources. Our Feral also logs 6422 `avoid|hazard`, 9031 `steer|leg` and 7727
`spacing|posture` events in these runs. The reference also has Bloodlust 41% of 0-125 s (cast on route pull 1),
Frantic Momentum 85% and Venomcursed Haste 52%. That makes Rip tick every 0.8-0.9 s against our 1.1-1.3 s and adds energy.
Fix: framework. Find the GCD gaps: join `rotation|cast_verified` gaps of 1.75 s or more with the movement events in the
same second (`telemetry`). The party Bloodlust on route pull 1 is the Restoration Shaman's rotation and the dungeon
guide's lust line, not Feral. Check: casts per in-combat minute in `audit24.py` output (target 50+).

### 4. Rake on one enemy in packs (Double-Clawed Rake build) - rotation DSL - ~40k/s
Reference: Rake 10.6/min, its bleed on 20 enemies in 125 s (Rake 155722: 30 runs, median 10.3 s); the cast hits 2
(Double-Clawed Rake 391700). SimulationCraft `aoe_builder`: `rake,target_if=refreshable,if=talent.doubleclawed_rake&(...|active_dot.rake<5)`
before Swipe, then `rake,target_if=refreshable,if=...spell_targets.swipe_cat<=variable.dotc_rake_threshold` (99 for this
build: every pack size). Swipe goes first only in Incarnation/Berserk or on Clearcasting (`swipe_cat,if=hero_tree.druid_of_the_claw&buff.bs_inc.up|buff.clearcasting.react&...`).
Ours: `103_feral.dsl:63-65` Rake only on the victim and on bosses, then Swipe (`:69`) or Shred (`:71`; ours 2.3-6.2 Shred
a minute, the reference none in 0-125 s).
Fix (proposed): in packs (`target_enemies_within(8) >= 2`), outside Incarnation and without Clearcasting 135700, `cast
1822 enemy_without_my_aura(155722, 8)` before Swipe. Inside Incarnation or with Clearcasting, Swipe first. Check: Rake
bleed targets per minute and Rake casts per minute against the reference (10.6).

### 5. Rampant Ferocity: no extra-Energy bonus, no target cap - spell script - +20k to +60k/s
DB2 391709: effect 0 = 5 (damage reduced beyond 5 targets), effect 1 = 100 (extra Energy on the bite adds up to 100%).
SimulationCraft `rampant_ferocity_t::composite_da_multiplier`: `combo_points * (1 + energy_mod * 100%)` (no bonus on a
free bite), with `reduced_aoe_targets = 5`.
Ours: `spell_druid.cpp:1714-1726` (`spell_dru_rampant_ferocity`) multiplies by combo points only. The energy share is
computed for the bite in `spell_dru_ferocious_bite_talents::HandleLaunch` (`:2105-2113`) but never reaches 391710.
`spell_dru_ferocious_bite_secondary` (`:1686-1704`) casts 391710 once per enemy, so `Spell.cpp:8929`'s square-root
target cap (`SqrtDamageAndHealingDiminishing`) never sees more than one target.
Fix: pass the bite's energy share with the combo points (CustomArg) and multiply by `1 + share * effect1/100` unless the
bite was free. Apply `sqrt(5 / N)` for N enemies struck past 5. Ours bites at a median 63 Energy, so the share is near 1
and the bonus near x2; the cap gives x0.65 at 12 targets. Check offline: `Logger.spells.dmgcalc=2` on one Ferocious Bite
against a dummy pack, Rampant Ferocity per hit = base x combo points x (1 + share). Then hits per bite against the
reference's 12.

### 6. Ravage arc reaches 71% of the Swipe radius - spell script / bot facing - ~25k/s
Reference: Ravage 12.3 hits per cast against Swipe 12.6 in 7+-target seconds (0.97). Ours: 6.9 against 9.7 (0.71). DB2
441591 effect 2: TARGET_UNIT_CONE_CASTER_TO_DEST_ENEMY, radius 8, SpellTargetRestrictions cone 110 degrees.
Ours: `spell_dru_ravage_arc` (`:1760-1776`) only removes the primary target. The cone is the core's, from the druid's
facing.
Fix: check where the shortfall comes from. Run one Ravage against a ring of dummies at 5-8 yd and compare the struck count
with Swipe's. If the core's cone search leaves out enemies whose bounding radius is in range, add the target's combat
reach to the cone radius check. If the bot faces the victim at the pack edge, the fix is in the framework's facing.
Every extra Ravage target also gets Dreadful Wound.

### 7. Dreadful Wound held 8 s per enemy against 42 s - follows 2, 3 and 6 - no separate fix
Aggravate Wounds 441829 (DB2: +0.6 s per Energy-cost cast, up to 8 s, ProcTypeMask2 = cast) is scripted
(`spell_dru_aggravate_wounds`, `:1782-1832`, generated proc entry from SpellAuraOptions). The reference keeps the wound
on its pack through Ravage every ~8.7 s and ~1 Energy cast a second. Ours has fewer Ravages (4.5/min) and casts (item 3).
Check after 2-3: Dreadful Wound run length per enemy (consecutive 441812 ticks on one enemy with gaps under 3 s, from
the telemetry's `damage|done` rows; reference median 42 s).

### 8. Prowl inside Incarnation for a stealth Rake - rotation DSL - ~5-10k/s
Reference: Prowl 102547 once per Incarnation (252071 allows one in combat), then Rake from stealth (Pouncing Strikes
390772, SimulationCraft `rake,if=buff.prowl.up|buff.shadowmeld.up`). Ours: no Prowl line in `103_feral.dsl`. Fix: in
Incarnation with aura 252071, `cast 102547` then Rake the victim. Shadowmeld needs a Night Elf; ours is Tauren.

### 9. Consumables not staged; potion only in boss fights - stage file / `_shared/trinkets.dsl` - a few percent
The reference has Flask of the Magisters 1235108, Void-Touched 1264426 (Agility) and Thalassian Phoenix Oil on 100% of
0-125 s. It drinks Potion of Recklessness 1236994 on route pull 1 (31% uptime). Ours: the stage carries none. The potion
rule fires only on `boss_fight` (`_shared/trinkets.dsl`). Fix: add the flask, rune and oil to the stage (the
`wow-bot-staging` skill). Whether the potion goes on the first big trash pull of a key is a routing call for the
supervisor.

## Implemented and agreeing (no fix)

Primal Wrath's Rip by combo points (`:1363-1405`, DB2 285381 effect 1 = 2 s x (1 + points)); Ravage from auto attacks,
Claw Rampage, Killing Strikes and Tiger's Fury (`:1314-1360`, `:1553-1650`, `:1955-1985`); Dreadful Wound on every Ravage
target (`:1730-1756`); Exacerbating Wounds and Tiger's Fury snapshot on Rip, Rake, Thrash and Dreadful Wound
(`:1872-1953`); Frantic Frenzy, 5 strikes 200 ms apart over the cone's targets, each striking every enemy within 8 yd
(`:2478-2543`; casts on cooldown as the reference, 1.7/min, half inside Tiger's Fury on both sides); Unseen Predator
ranks 1-3 with Swipe at more than 3 enemies (`:2054-2086`, SimulationCraft `UNSEEN_SWIPE_TARGETS = 3`); Primal Fury once
per cast on a critical generator (`:1522-1550`, spell_proc 100 ms); Overflowing Power, Soul of the Forest
(`:1407-1460`); Apex Predator's Craving free bite (`103_feral.dsl:50`, spell_proc 2026_12_14_23); Halazzi's Fury 2pc
(`spell_dru_feral_12_1_2pc`, 2026_12_19_20); the 4pc is a duration spell modifier on Incarnation (core). Voracious Heart
of Ula'tek (Devour Morsel 1305374 lands on ours: 1.1% of damage), Twisted Horror's Tendril (Void Eruption 1310209,
Devastating Power 1310414 in `spell_item.cpp`), Band of the Swarmcaller (Acidbrood Scourge 1310088), the core runes
(Rune of Unleashed Fire 1286970, Rune of Lingering 1287663), Arcanoweave Insight 1229746 (`spell_item.cpp`).

## Open, not measured

- Buff uptimes on ours: the `Combat|metrics|aura` stream holds 44 rows for the Feral in these runs. So Unseen Predator's
  Craving (reference 93%), Halazzi's Fury (65%), Frantic Momentum (85%), Clearcasting (41%), Sudden Ambush (31%),
  Incarnation (33%, 30 s with the 4pc) cannot be compared. A run with aura telemetry for these ids is needed before
  calling any of them wrong.
- Akil'zon's Rite 1297664 (Mastery, 47% uptime on the reference) and Venomcursed Haste 1307927 / Mastery 1307922 have no
  script or spell_proc row in ours. They work only if their item's or enchant's DB2 proc data drives them. Check the
  source item and whether ours ever applies them.
- Swipe critical-strike rate: the reference's Swipe crits 84% (Sudden Ambush, crit procs, Lycara's Teachings). Our
  telemetry has no crit flag on spell damage, so the Primal Fury combo point rate cannot be compared.
