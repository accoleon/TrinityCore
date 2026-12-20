# Restoration shaman: ours against the +24 reference, ranked fix list (item 1903)

Reference: Warcraft Logs `Rq8vjW6TXLaMwYPA#1`, Shaman-Restoration (actor 3), fight time 0-125 s (route pulls 1-10), 106
in-combat s, unless a line says "whole run" (1605 active s, `docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk.json`).
Healing: `wcl-ref events 12825 --type heal` (player-sourced heals; totem heals such as Healing Stream Totem 52042 are the
totem's and are not in it). Ours: the 20 +24 parties of `i1903bm` runs 3-4 (8137 in-combat s; heals from the telemetry's
`heal done`, effective). Code: the `bots` branch at `2a75699e3f2`.

## Build (reference player, from the log's talentTree)

- Hero tree: **Totemic** (Surging Totem 444995/455630, Whirling Elements 445024, Oversized Totems, Totemic Rebound 445025,
  Amplification Core 445029, Lively Totems 445034, Splitstream 445035, Imbuement Mastery, Supportive Imbuements, Wind
  Barrier, Earthsurge 455590).
- Spec: Acid Rain 378443, Healing Rain, Deluge, Unleash Life 73685 + Earthen Accord 1271104, Stormstream Totem (1267016,
  1267093 x2, 1267120), Deeply Rooted Elements 378270, Ancestral Awakening 382309 (2 ranks), Tidal Waves, Tidewaters,
  Coalescing Water, Primal Tide Core, Living Stream, Water Totem Mastery, Totemic Momentum, Quickstream, White Water,
  Earthliving Weapon, Primal Catalyst, Ancestral Reach, Torrent, Resurgence, Echo of the Elements, Spirit Link Totem, Healing
  Tide Totem, First Ascendant, Spouting Spirits, Elemental Attunement, Spiritual Awakening; class: Chain Lightning, Lava
  Burst, Nature's Swiftness, Totemic Projection, Instinctive Imbuements, Elemental Orbit, Ancestral Vigor (2), ...
- Gear: tier set 2065 five pieces = 2pc 1296629 (Healing Wave/Chain Heal: chance to place an 8 s Healing Rain at the
  target) + 4pc 1296630 (watery shield 1300642 in Healing Rain); trinkets Soulcoiler Ritual Vessel 270162 (on use 1291894,
  party barriers) and Twisted Horror's Tendril 281215; weapon Jan'thrazet, the Soul Fang 271092 (1298085, Soul Fang
  Alacrity haste); Aqirbane Reliquary (zone-only); crafted Farstrider's Plated Bracers, Spellbreaker's Rebuke, Masterwork
  Sin'dorei Band and the other pieces carry no ItemEffect. Enchants: Rite of the Hash'ey, Mark of the Magister, Amirdrassil's
  Grace, Empowered Rune of Avoidance, Eyes of the Eagle x2, Shaladrassil's Roots, +41 Intellect & 4% Mana.

## Damage: what the gap is made of

Acid Rain 378597 is 89% of the reference's damage. Damage per second = pulses per second x enemies per pulse x damage per
hit:

| | pulses/s | enemies/pulse | per hit | Acid Rain /s |
|---|---|---|---|---|
| reference | 0.61 | 5.14 | 23.1k | 77.7k |
| ours | 0.52 | 2.06 | 21.9k | 26.0k |
| ratio | 0.85 | 0.40 | 0.95 | 0.33 |

Enemies per pulse is the pack size (ours strikes 0.95 of its 2.3-enemy packs; at 7+ packs 5.02 against the reference's
5.51, both at Acid Rain's 5-target cap, DB2 378597 EFFECT_1 = 5, `spell_shaman.cpp:1918`). The pulse rate is a defect
(row 1). At 7+ packs the 0.73 is pulses (0.80) x enemies (0.91).

## Ranked fix list

### 1. The Surging Totem's Healing Rain pulses unhasted (Acid Rain pulse every 2.0 s; the reference's every 1.3-1.75 s)
- Reference: Acid Rain volleys of one rain 1.28-1.77 s apart, varying with the haste procs (Soul Fang Alacrity 1305360,
  Venomcursed Ascendance 1317581, Bloodlust).
- Ours: intervals between our Acid Rain volleys peak at exactly 2.0 s (1481 of 4121 intervals at 2.0 s, 18 at 2.1 s,
  none slower); a second peak at 1.7 s (358) is the shaman's own Healing Rain from the 2pc, which the shaman casts and its
  haste shortens. `spell_sha_surging_totem` (`spell_shaman.cpp:1990`) has the **totem** cast Healing Rain 73920 on itself,
  so `spell_sha_healing_rain` (`:1878`, EFFECT_2 periodic dummy, 2000 ms) takes the totem's haste (none) for its period.
- Fix (`spell_shaman.cpp`, `spell_sha_healing_rain`): `DoEffectCalcPeriodic` on EFFECT_2 - when the aura's target is a
  totem, scale the amplitude by its owner's haste (the owner's `ModCastingSpeed`/spell haste, as the core does for a
  player-cast hasted periodic). Pulse count per totem then follows the shaman's haste.
- Expected: about 2.0/1.7 = 1.18x Acid Rain and Surging Totem Healing Rain healing; about 4.6k/s overall, 26k/s at 7+.
- Check: slice, Restoration with Surging Totem on 5 dummies: Acid Rain volley interval = 2.0 s / (1 + the shaman's haste),
  the same as a 2pc rain's.

### 2. Ancestral Awakening never heals (MISSING 382311; 19.3k/s of healing, 10% of the reference's player-sourced healing)
- Reference: 18 heals in the window (162 whole run), 15.1M whole run.
- Mechanic: DB2 382309 "When you heal with your Healing Wave or Riptide you have a $s2% (30%) chance ... instantly healing an
  injured friendly party or raid target within 40 yards for $s1% (15%, two ranks) of the amount healed. Critical strikes
  increase this chance to $s3% (60%)". EFFECT_0 is PROC_TRIGGER_SPELL with no trigger spell: nothing happens without a
  script.
- Ours: no reference to 382309/382311 in src/ or sql/; ours deals none.
- Fix (`spell_shaman.cpp` AuraScript on 382309 + `spell_proc` row: SpellFamilyName 11, Healing Wave and Riptide masks, heal
  phase): roll EFFECT_1 (EFFECT_2 on a critical heal), cast 382311 at the most injured ally within 40 yd with
  BASE_POINT0 = EFFECT_0 percent of the heal (rank sums per DB2).
- Check: slice, Healing Wave on a hurt ally: 382311 heals on about 30% of non-critical and 60% of critical heals, 15% (per
  rank) of the amount.

### 3. Unleash Life is never cast (ref 2.3/min in the window, 1.2/min whole run; ours 0)
- Mechanic: 73685 heals and raises the next Riptide/Chain Heal/Healing Wave 25% (+20% with Earthen Accord 1271104, a
  class-mask modifier that needs no script) and cuts its cast time 30%. Reference casts it on the hurt melee/tank right
  before a Chain Heal or Healing Wave (39.4, 68.2, 92.8, 113.2 s).
- Ours: no 73685 row in `264_restoration.dsl`.
- Fix (DSL): before the Chain Heal and Healing Wave rows (`264_restoration.dsl:100`-`:126`), `when knows(73685) and
  ready(73685) and in_combat and target_hp_pct <= 90 -> cast 73685 party_member`.
- Check: Unleash Life 1-2 per in-combat minute in a +24 run, each followed by Chain Heal or Healing Wave.

### 4. Chain Heal against Healing Wave: ours 2.15 Chain Heal and 16.4 Healing Wave casts/min, the reference 9.1 and 10.2 (whole run 7.7 and 5.3)
- Reference healing per in-combat second: Healing Wave 51.7k, Chain Heal 45.6k, Riptide 29.7k, Healing Rain 28.5k,
  Ancestral Awakening 19.3k, Earthliving 10.1k, Unleash Life 5.5k. Ours: Healing Wave 17.5k (70% overheal), Chain Heal
  16.6k + Totemic Rebound's 458357 1.7k, Riptide 10.7k, Healing Rain 7.3k (78% overheal), Stormstream 8.0k, Earthliving 2.3k.
  Ours heals less because our party takes less damage on small packs; the split is the defect.
- Chain Heal carries Deluge, Ancestral Reach, Totemic Rebound (a second Chain Heal from the totem), Whirling Earth
  (Earthliving on every target) and the 2pc's Healing Rain; with the pack on the tank and the melee, two or more members are
  hurt nearly always.
- Ours: the Healing Surge rows (`264_restoration.dsl:102` projected under 60%, `:124`/`:126` at 90/80%) take the global
  cooldowns; Chain Heal needs two members at 90% or less (`:100`, `:119`, `:123`).
- Fix (DSL, proposed): in a party, Chain Heal ahead of Healing Wave when two or more members are under about 95% within
  Chain Heal's jump range; Healing Wave for one member low and alone. Fit the threshold to the reference's Chain Heal:Healing
  Wave ratio (about 1:1 in packs, 1.5:1 whole run).
- Check: +24 run, Chain Heal 6-9/min, Healing Wave overheal falls.

### 5. Chain Lightning at big packs (24.6k/s at 7+ targets, MISSING there; low confidence: one cast, 16 reference seconds)
- Reference: 1 Chain Lightning in the window (131k x 3, critical), 9 casts whole run; its free global cooldowns at big packs
  go to heals.
- Ours: `264_restoration.dsl:131` needs `count(party_members, hp_pct <= 90) == 0` in a party, which never holds with a pack
  on the tank, so no damage spell is cast at big packs; on small packs with the party healthy it casts Flame Shock
  (`:134`), Lava Burst (`:136`) and Lightning Bolt (`:138`).
- The reference casts Lava Burst 2.2/min, Flame Shock 1.8/min and Lightning Bolt 1.6/min over the whole run (bosses and
  small pulls), none in this big-pack window: our single-target damage spells are not wrong in themselves; their place
  (small packs, healthy party) matches.
- Fix (DSL, proposed): a Chain Lightning row at 5 or more enemies within 10 yd of the victim, gated by projected health
  (no member projected under 70%) instead of "no member at 90%", ahead of Flame Shock/Lava Burst; Flame Shock and Lava Burst
  only below 3 enemies.
- Check: Chain Lightning casts in 7+ packs when no member is projected low; healing not lost (deaths unchanged).

### 6. Healing Stream Totem 1.2/min against 2.8 in the window (2.6/min whole run)
- Ours: `264_restoration.dsl:117` needs two members at 95% or less. The reference keeps it on cooldown (Water Totem Mastery,
  Totemic Momentum shorten it; Primal Catalyst, Splitstream, Quickstream ride on it; Lively Totems casts a free Chain Heal on
  each summon).
- Fix (DSL): Healing Stream Totem on cooldown in combat in a party.
- Check: Healing Stream Totem 2.5/min.

### 7. Soulcoiler Ritual Vessel never used (reference 0.45/min whole run; ours 0)
- Ours: `_shared/trinkets.dsl` uses an on-use trinket in a party only with `enemies_within(10) >= 4` round the bot; the
  healer stands at range, so it never qualifies outside a boss. A party barrier, not damage.
- Fix (DSL, proposed): a healer condition (four or more enemies within 10 yd of the tank, or a party member projected under
  70%).

### 8. Totemic Projection 1.5/min against 2.8 (whole run 1.4)
- Ours `264_restoration.dsl:73` moves the totems only when the Surging Totem stands over 8 yd from the victim; ours strikes
  0.95 of its pack per pulse, so placement is not losing damage now. No change proposed.

## Implemented correctly

Acid Rain (5-target cap, at the rain), Surging Totem keeps the rain for its duration and follows Totemic Projection
(`spell_shaman.cpp:1878`-`:1990`), Amplification Core, Tidewaters, Whirling Elements motes, Totemic Rebound Chain Heal
458357, Deluge marker, Stormstream Totem, Restoration 2pc (`:5180`, spell_proc row in
`2026_12_09_26_world_class_set_12_1_shaman_evoker.sql`) and 4pc (`:1933`), Deeply Rooted Elements/Ascendance (ours heals
with Restorative Mists 294020), Earthliving, Void Eruption 1310209 (0.96 of its pack per volley, both sides), Twisted
Horror's Tendril, Jan'thrazet, runes.

## Not resolved

- The reference's second Acid Rain stream (31% of its pulse intervals under 0.6 s, ours 15%) is the 2pc's 8 s Healing Rain
  at a Healing Wave/Chain Heal target; ours places it too (the 1.7 s peak). Whether its proc rate matches is not measured
  (no set-bonus events in this telemetry; `Bot.Debug.SpellHits` emits them).
- Venomcursed Mastery 1307922 (40% uptime on the reference) has no code; source not identified.
