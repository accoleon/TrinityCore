# i1903ay: Outlaw, Feral and Restoration gaps against the reference Hoardmonger fight (item 1903)

Base: slice/i1903aw ad3bd5834f3 (not yet on bots). Staging: `../i1903ai/den-key2.stage` (+2), through The Hoardmonger,
three concurrent party copies per wave. Wave 1 (build 1bec6ae89e5): parties c, d, e = encounters 3, 1, 2. Wave 2 (build
41da88e23d2, the Healing Rain pulse fix): parties f, g, h = encounters 4, 5, 6. 0 deaths in all six pulls (kills 25.5-30.7 s).
Slice loggers `spells.{rogue,druid,shaman,dmgcalc}=2`. Check `i1903ay.check` 6/6 (`check.txt`, wave 1). Raw windows:
`RAW-WINDOWS.md`. Reference: Rq8vjW6TXLaMwYPA fight 1, The Hoardmonger window 278.7-515.1 s.

Readers: `breakdown.py` (new: damage per second by ability on the boss, ours pooled over encounters from encounter_spell
against the reference player's damage events: dps, hits per minute, mean per hit, critical share), `../i1903aw/census.py`,
`../i1903aw/critroll.py`, `../i1903as/prehit_taken.py`.

## Per-spec dps, The Hoardmonger (`dps-per-pull.txt`; reference +24)

| spec | i1903aw a | b | ay d (1) | e (2) | c (3) | f (4) | g (5) | h (6) | ay pooled | ref |
|---|---|---|---|---|---|---|---|---|---|---|
| kill (s) | 30.5 | 33.0 | 29.6 | 30.7 | 27.2 | 27.7 | 25.5 | 29.9 | | 236 |
| Brewmaster | 118,193 | 109,705 | 111,100 | 131,963 | 159,370 | 155,006 | 110,525 | 115,823 | 130,429 | 115,164 |
| Feral | 230,246 | 202,917 | 263,760 | 241,955 | 307,139 | 291,873 | 309,567 | 293,512 | 283,386 | 227,323 |
| Restoration | 17,821 | 16,037 | 17,016 | 32,614 | 32,698 | 14,284 | 30,437 | 34,565 | | 24,196 |
| Arms | 244,520 | 240,507 | 236,580 | 217,356 | 192,759 | 243,416 | 266,204 | 194,876 | 224,348 | 259,096 |
| Outlaw | 184,743 | 167,328 | 192,208 | 167,007 | 199,290 | 172,077 | 235,713 | 172,752 | 188,625 | 210,758 |

`breakdown-pooled-i1903aw-ab.txt` (before), `breakdown-pooled-cde.txt` (wave 1), `breakdown-pooled-fgh.txt` (wave 2),
`breakdown-pooled-c-h.txt` (all six). Casts per minute: `casts-per-minute-<encounter>.txt`.

## 1. Outlaw (pooled ours 188.6k vs 210.8k)

Term by term (pooled i1903aw a+b -> ay six pulls, dps on the boss; reference in brackets):
- **Scoundrel Strike 1265918: 0 -> 6.9k (9.1k), 14.1/min (13.2)**. Gravedigger's rank spell 1265862 ("When you spend 5
  or more combo points on Dispatch, strike with Scoundrel Strike", EFFECT_0 = 5) had no handler: SpellMgr only turned its
  self-damage effect 2 into a dummy. SimulationCraft `trigger_scoundrel_strike` fires it from Dispatch and Coup de Grace.
  Fix: `TriggerScoundrelStrike` in `spell_rogue.cpp`, called by `spell_rog_finisher_combo_point_damage` (Dispatch, the
  free 4-piece Dispatch at the maximum) and `spell_rog_coup_de_grace` (the combo points before Coup de Grace's bonus).
  Server.log: `Gravedigger 1265862: Saedragliaxc finisher 2098 at 6 combo points -> Scoundrel Strike on ...` (107 in wave 1).
- **Instant Poison 315585: 0 -> 3.1k (4.0k), 113.9/min (102.8)**. The rotation's first poison row was Wound Poison 8679,
  so the lethal slot held Wound Poison (8680: 1.6k dps). Fix (DSL `260_outlaw.dsl`): Instant Poison 315584 first.
- **Between the Eyes 8.8/min (12.2)**: not a defect found. Over whole i1903as runs (trash and boss) Between the Eyes
  outnumbers Dispatch 129:92 and Ace Up Your Sleeve resets 46 of 129 casts (36 %; 6 % per combo point at rank 2 x 7);
  every roll of Roll the Bones in those logs landed set 2 or better. The reference casts 48 Between the Eyes in 236 s
  (Ace Up Your Sleeve, Gravedigger and Restless Blades x1.3 under Triple Threat, 0.89 uptime); a 30 s pull's opener spends
  the first cooldown and leaves 1-2 Restless Blades windows, so 8.8/min is the short fight.
- **Per hit, uniform 0.75-0.85 before armor** (`prehit_taken.py`, i1903aw logs): Dispatch 0.79, Main Gauche 0.81-0.85, Pistol
  Shot 0.85, Killing Spree 0.73-0.79, Unseen Blade 0.80-0.84, Scoundrel Strike 0.75 (DmgDone post 24.4k vs 32.4k). Attack
  power at the cast is 3807 against the reference's 4080 (0.93, the 7 % stat gap of i1903q); the rest is not found.
- **Adrenaline Rush share**: ours `13750:p20` on Sinister Strike and Dispatch (DmgDone mods) against the reference's clean
  x1.22 (i1903as); no client-data source raises effects 3/4 but Menacing Rush 1256630. No defect.
- **Roll the Bones**: the reference shows Triple Threat on 0.89 of its hits, Double Trouble 0.10, Loaded Dice 0.59, no
  One of a Kind or Jackpot. Our roll odds are 55/30/10/5 with Sleight of Hand lifting a result one level at 20 %;
  SimulationCraft uses 56/28/12/4 with Sleight of Hand scaling results 2-4 by +20 % (`random_roll`). Not changed.
- Blade Flurry 22482/429951 (8.0k on the reference boss) needs a second enemy; the +2 Hoardmonger is fought alone.

## 2. Arms (pooled ours 224k vs 259k)

- `CritRoll` Mortal Strike on the boss, six pulls: 60 rolls, mean chance 41.2 %, realized 0.30 (i1903aw 39.3-43.3 %).
  The reference's Mortal Strike critical share is 0.48 (n 75), its auto attack share 0.39 (n 112), Bladestorm 0.43.
- Rating: the reference player's combatant sheet (`wcl-ref players 12825 --ref Rq8vjW6TXLaMwYPA#1`) holds Critical Strike
  1115, Haste 1167, Mastery 830, Versatility 543, Strength 3238; the stage's crit rating is 1038 (i1903aw): 77 rating
  (about 1.8 points at the bot's 24.6 % from rating) of the 4-8 point gap. Devastating Power (Twisted Horror's Tendril
  281215, 1.0 uptime on every reference player) and Halazzi's Rite are implemented and equipped. Not fixed.
- Mortal Strike rolls 41 % but crits 0.30 over 60 (1.7 standard deviations): the next read is whether the `CritRoll`
  chance is the one `Unit::SpellCriticalDamage`/`IsSpellCrit` uses for Mortal Strike's hit, not only the launch roll.

## 3. Feral Ravage (2.0-3.6/min -> 9.5/min; reference 7.4)

Ravage sources (client data): the auto attack 5 % x Limb from Limb 1.3 (`spell_dru_ravage`), Claw Rampage 441835 (20 % on
Shred/Swipe/Brutal Slash during Berserk), Killing Strikes after the first Tiger's Fury. Incarnation: Avatar of Ashamane
102543 "grants all of your known Berserk effects", but every Berserk check read `HasAura(106951)`, which Incarnation does not
apply: Claw Rampage, Overflowing Power and Berserk's generator combo point never ran in Incarnation (the reference build
and ours cast Incarnation). Fix: `IsInCatBerserk` (Berserk or Incarnation) in `spell_druid.cpp`, Berserk effect 1's value
for the generator point under Incarnation. Wave 1 Server.log: 18 `Claw Rampage 441835` and 48 `Ravage 441583 ... auto
attack` lines. Ravage on the boss 9.5/min pooled (8.9 wave 1), dps 46.3k vs 30.8k; Ferocious Bite + Ravage 17.2/min vs 18.1.

## 4. Restoration (dps pooled 26.5-27.4k vs 24.2k)

- The reference's Acid Rain 378597 is half its damage (12.2k, 32 hits/min) from Surging Totem 444995 dropped every
  25-34 s (8 casts). Our party row cast Surging Totem only with two members at 95 % or less: 0 casts in i1903aw. Fix (DSL
  `264_restoration.dsl`): in a party, Surging Totem on cooldown at the tank in combat. Waves 1-2: cast at 2.1-6.2 s and
  27.2-28.8 s of the pull.
- Acid Rain stayed at 4-5 hits/min (two per totem). Wave 1: the Acid Rain cast from the shaman carried only
  IGNORE_CAST_IN_PROGRESS; wave 2 makes the pulse heal and Acid Rain triggered casts (`RainPulseTriggerFlags`) with a
  failure line: 105 Acid Rain hits on trash before the boss, 2 failures (results 118, 71). On the boss the totem's Healing
  Rain heals pulse at +2.1, +4.1, +6.1 s after the drop and then stop until the next totem (encounter 6: heals at 2.1, 4.1,
  6.1, 27.6, 29.6 s; Acid Rain at 4.1, 20.1, 29.6 s). Open: what ends the totem's 25 s Healing Rain after 3 pulses.
- Lava Burst 285452 7.2-8.9 hits/min (2.5) and Flame Shock 34/min (14.5): ours spends its free globals on damage in a fight
  where only the tank is hurt; the reference casts Chain Heal 37 times.

## 5. Above the reference

- **Feral 283k vs 227k**: Unseen Slash bleed 1271863 2.78x (28.5 ticks/min vs 17.3, 84.5k per tick vs 50.2k), Ravage 1.50x
  (per hit 293k vs 251k with critical share 0.56 vs 0.41), Devour Morsel 1305374 (on-use trinket) 24/min vs 4.3. Part is the
  30 s pull: Incarnation's 20 s and the trinket's window cover most of it (reference Incarnation uptime 0.42). The Unseen Slash
  tick and rate are the next read (`spell_dru_unseen_slash_bleed` carry; Unseen Predator chance per combo point).
- Brewmaster 130k vs 115k: Tiger Palm 0.98 dps ratio, within the pulls' spread (110-159k).
