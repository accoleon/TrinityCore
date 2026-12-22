# i1903el: every talent, set bonus and item effect of the +24 reference party on our core

Offline: client data, code, SimulationCraft, the reference log and our archives. No party was staged, so no rate or size on this build
is measured; every "ours" figure below comes from before it. The checks are at the end.

- Reference: Warcraft Logs `Rq8vjW6TXLaMwYPA#1`, 27.4 minutes, whole run.
- Ours: `i1903dj` wave 5, runs 8 and 9 (revisions eaab71bd56ff and aac46d1dbf38), boss encounters only: the only place an archive holds
  every aura and heal. Trash counts come from the damage events of `i1903df` and `i1903dj`. `i1903dg` and `i1903dh` were not opened.
- `effects.txt` (`effects.py`): every aura, damage, heal and cast id of both sides, a minute, with uptime or median size.

How to read "reference / ours": the reference fights 7 and more enemies most of the time, ours one boss. Hits a minute are therefore not
comparable for area effects. Our uptimes include the time a bot is dead: it is alive about 55% of the encounter as Feral, Arms and
Outlaw (48-56%), 74% as Restoration, 100% as Brewmaster. "Alive" figures are divided by that.

Verdicts: **matches** (size or rate seen on both sides and explained), **wrong amount or rate**, **never happens**, **no effect in this
content**, **not visible in logs** (nothing in a log names it; the evidence is then the code read against the tooltip, or the client data
modifier and the spells it reaches). 

matches: 180. not visible in logs: 198. no effect in this content: 49. wrong amount or rate: 15. never happens: 11. These are the state before this branch and, for rows that say so, before the branch named in the last column.

## What was wrong and is changed

| effect | before | now | expected effect |
|---|---|---|---|
| Aura type 269: "deals N% less damage to you" | the core read it as "ignores the target's resistance", so a debuff of -5% did almost nothing | `SPELL_AURA_MOD_DAMAGE_DONE_TO_CASTER`, applied in `Unit::SpellDamageBonusTaken` and `Unit::MeleeDamageBonusTaken` when the aura's caster is the one struck | survival: Feral 4% (Dreadful Wound 441812), Outlaw 5% (Smoke 441247 through Fazed 441224); Brewmaster unchanged: its script already took Breath of Fire's 5% off, that part is removed |
| Rune healing 1263002, 1287665, 1287908 | base value 6153 | 2051 | our rune healing falls to a third |
| Strike for the Heart 441845 | 5% of maximum health on every bleed or strike | Mangle of a Guardian | the Feral loses about 25k healing a second it never has in retail |
| Ursine Vigor 377842 | 15% maximum health all the time | 4 s after Bear Form, armor included | the Feral loses 15% maximum health outside that window |
| Recuperator 378996 | nothing | 1% of maximum health every 3 s during Slice and Dice | Outlaw about 2.3k healing a second |
| Pain and Gain 382549 | only warrior spells triggered it | any damage taken, every 10 s | Arms about 1k healing a second |
| Thousand Cuts 441346 | nothing | auto-attacks renew Unseen Blade 4.5 times a minute, more with haste | Unseen Blade towards 10 a minute, so more Coup de Grace |
| Honed Reflexes 391271 | 5% more damage on every enemy struck | only on an interrupted enemy, 10 s | Arms damage falls by up to 5% |
| Loaded Dice 256170 | after every beneficial cast | after Adrenaline Rush | Roll the Bones sets as in retail |
| Wild Strikes 382946 | after any swing | after a critical swing | slightly less haste |
| Apex Predator's Craving 391881 | 4% a Rip tick | 4% divided by (enemies with Rip)^0.15 | 2.9% at eight enemies |
| Heart of the Wild 1261867 outside a form | nothing, and no rotation row | Wild Growth at 750% on five allies; Feral row at two members at 75% health or less; `BotRotationMgrDsl.cpp` leaves the form for it | the reference healed 2.5M a use, 1.0M of it effective, ten uses |
| Fluid Form 449193 | Rake, Shred, Skull Bash and Mangle did not change the form | they do; Feral row: Rake first when out of Cat Form | saves Cat Form's global cooldown |

**Aura type 269.** 73 spells in the client data carry it. Demoralizing Shout 1160 (-20), Eye of Tyr 387174 (-25), Pulverize 80313 (-35)
and Breath of Fire 123725 (-5) all read "deals N% less damage to you"; Demeaning Taunt 1294855 pairs -90% damage done with +900 here, which
leaves its caster at full damage. No spell in it reads as ignoring resistance. It changes every such spell in the game, not only these builds.

**The recurring cause.** With no `spell_proc` row the core generates one from the client data's proc flags. The spell the tooltip names is
not in those flags, so the talent procs from everything that matches them. `procs.txt` lists every proc talent of the five builds with its
flags, tooltip, row and script; all were read, and the rows above are the ones whose tooltip names a narrower source.

**Unhandled aura types.** Every aura of the builds, their items and triggered spells (880 spells) was matched against the core's handler
table. The types without a handler are button counters, animation and screen effects, player-versus-player modifiers and Palmed Bullets' stack trigger (scripted).
Fazed's effect 5 (type 645, -5) has no tooltip text and stays unhandled.

## For other branches

| owner | entry | exact change |
|---|---|---|
| i1903ei | Touch of Death 325095 | on Touch of Death 322109's damage, take effect 0 (200) percent of the damage off the Stagger pool |
| i1903ei | Gai Plin's Imperial Brew 383700 | heals 149k against 366k a Purifying Brew; the amount is a share of the purified Stagger, so it follows the pool's size |
| i1903ei | Oxen Fortitude 1242197 | Purifying Brew 119582 `AfterCast`: with an own Niuzao alive, cast 1242197 on it with a base amount. Its size is not in the client data (reference 0.6M-2.4M with overhealing); compare it with the purified amount first |
| i1903ei, i1903ek | `Unit.cpp`, `spell_monk.cpp` | both branches edit these files; the Breath of Fire block in `spell_monk_stagger::Absorb` must stay removed, or the 5% counts twice |
| i1903eb, i1903dy | Soulcoiler Ritual Vessel, Spirit of Hunger | nothing beyond those branches |
| i1903ej | Execute, Overpower, Sudden Death, Tactician | no defect found in the trigger rules |

## Left open

- **Heart of the Wild's threshold** (two members at 75% health or less within 30 yd) is chosen, not read from the reference, whose uses
  come 120-205 s apart. The next party run should read its `unshift` lines and the healing of 48438.
- **Killing Spree** struck for 0.67 of the reference where Sinister Strike has 0.75 and Dispatch 0.90. `../i1903dr` changed its place and
  haste after these archives: measure before changing it.
- **Fixed in this tree, not measured by any archive**: Healing Tide Totem, Earthliving, Earth Shield and Tidewaters criticals, Tidecaller's
  Guard, Cloud Cover, Alacrity, Fatal Flourish, Anger Management.
- **Cosmetic**: Spirit Link writes no log line, Tricks of the Trade's marker 59628, Aspect of Harmony's 450526 and 450531, Overflowing Power 405069.

## Checks

| check | result |
|---|---|
| `./dev-loop.sh --stack i1903el`, revision c58ce1a45379 | built, booted, revision ok |
| `boot.check` (output `boot-check.txt`) | 12 of 12; `../i1903dr/boot.check` 10 of 10, `../i1903dp/passives.check` 9 of 9 |
| `DBErrors.log` against the boot before the change (b87d0c560c3) | no new line; one line about 441346's missing `spell_proc` row is gone |
| `Validate()` | the same 53 refusals as before the change; 5439 -> 5449 scripts validated, ten new bindings |
| `wow-sql-migration check` | ok, 0 pending |
| `tests/run-offline-tests.sh` | 719099 assertions in 366 cases pass |
| `compile_dsl.py --verify-migrations`, `dslcheck.py --check-engine`, `tools/tests/{rotation-dsl-tree,dslcheck-pool,dslcheck-siblings,dslview-kits}.py` | pass |
| the changed mechanics in a fight | **not run** |

For the next party run: 458724 and 1271964 only as described above, 426605 and 382551 present, 441144 near 10 a minute, one 256171 per 13750, rune heals at
a third, `unshift` lines and 48438 heals of the Feral, and damage taken by the Feral and the Outlaw.

## Verdict of every entry

"modifier" rows are passive modifiers whose class mask or label reaches spells the player has (`talent-audit`, read against this tree).

### Feral

| entry | verdict | evidence: reference / ours | fix or owner |
|---|---|---|---|
| Swipe 213764 | matches | 106785 64.50 / 4.71 a minute, 29.5k / 29.6k |  |
| Empowered Shapeshifting 441689 | not visible in logs | checked against client data and code | `../i1903ds` |
| Bestial Strength 441841 | not visible in logs | checked against client data and code | `../i1903ds` |
| Exacerbating Wounds 1271839 | matches | Rip and Rake 1.08x on Dreadful Wound | `../i1903ds` |
| Mastery: Razor Claws 77493 | not visible in logs | checked against client data and code | `../i1903ds` |
| Feral Druid 137011 | not visible in logs | checked against client data and code | `../i1903ds` |
| Feral Overrides Passive 197692 | not visible in logs | modifies Bear and Moonkin spells |  |
| Feline Adept 300349 | no effect in this content | Remove Corruption in Cat Form | `../i1903ds` |
| Druid 462069 | not visible in logs | dummy; the damage modifier names label 3959, equipment spells |  |
| Feral Druid 462070 | not visible in logs | checked against client data and code | `../i1903ds` |
| Waiting for Energy 1249752 | no effect in this content | Single Button Assistant marker |  |
| Feral Druid 1256992 | no effect in this content | player-versus-player modifiers |  |
| Ursol's Vortex 102793 | no effect in this content | no cast on either side | `../i1903ds` gave it its area trigger script |
| Typhoon 132469 | not visible in logs | checked against client data and code | `../i1903ds` |
| Apex Predator's Craving 391881 | wrong amount or rate | the chance is divided by the bleeding enemies to the power 0.15 (SimulationCraft `rip_t::tick`); reference 217 procs in 6786 Rip ticks (3.2%), ours a flat 4% | **fixed here**: script; lowers the procs in packs |
| Circle of Life and Death 400320 | matches | bleed periods and Primal Wrath's Rip duration | `../i1903ds` |
| Ursoc's Spirit 449182 | not visible in logs | checked against client data and code | `../i1903ds` |
| Lacerating Claws 1244632 | not visible in logs | checked against client data and code | `../i1903ds` |
| Pack's Endurance 441844 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Strike for the Heart 441845 | wrong amount or rate | heal 458724 of 5% maximum health 0 / 24.6 a minute at 61k: the heal is the Guardian half ("Mangle heals you") | **fixed here**: Mangle only, Guardian only |
| Feral Instinct 16949 | not visible in logs | passive aura of a type the core applies |  |
| Remove Corruption 2782 | matches | cast 0.26 / 1.27 a minute |  |
| Soothe 2908 | no effect in this content | nothing to soothe in our encounters |  |
| Thick Hide 16931 | not visible in logs | passive aura of a type the core applies |  |
| Nurturing Instinct 33873 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Infected Wounds 48484 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Killer Instinct 108299 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Feline Swiftness 131768 | not visible in logs | passive aura of a type the core applies |  |
| Predator 202021 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Verdant Heart 301768 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Improved Barkskin 327993 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Berserk 343223 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Natural Recovery 377796 | not visible in logs | passive aura of a type the core applies |  |
| Ursine Vigor 377842 | wrong amount or rate | 393903 (+15% health and armor) 6.3% / 54.7% uptime: every cast granted it; the armor effect got no value | **fixed here**: Bear Form 5487 only; both effects get the value |
| Matted Fur 385786 | matches | 385787 1.20 / 1.23 a minute, 4.1% / 5.0% |  |
| Dreadful Bleeding 391045 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Berserk: Heart of the Lion 391174 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Instincts of the Claw 449184 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Oakskin 449191 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Fluid Form 449193 | never happens | Rake, Shred and Skull Bash went through in any form but did not change it; the reference is back in Cat Form with the Rake or Shred after Heart of the Wild | **fixed here**: the cast changes the form |
| Savage Fury 449645 | matches | 449646 1.68 / 1.29 a minute, one per Tiger's Fury; the generated proc took any beneficial cast | **fixed here**: Tiger's Fury only |
| Grievous Wounds 474526 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Rip 1079 | matches | 1079 247.29 / 27.28 a minute, 34.1k / 38.4k |  |
| Rake 1822 | matches | bleed 33.1k / 33.7k, hit 38.1k / 33.2k |  |
| Dream Surge 433831 | no effect in this content | Keeper of the Grove; the build is Druid of the Claw |  |
| Thriving Growth 439528 | no effect in this content | Wildstalker; the build is Druid of the Claw |  |
| Ravage 441583 | matches | 441585 6.7 / 5.0 a minute. 83k over 5.6 enemies a cast against 273k on one: the primary target takes the full strike |  |
| Fount of Strength 441675 | not visible in logs | code against tooltip: Fount of Strength 441675: the druid's maximum health is raised by its effect 2 percent while Frenzied Regeneration lasts; the health percent is kept, as the core's maximum health percent aura does |  |
| Wildshape Mastery 441678 | no effect in this content | 441685 / 441686 / 441688: Bear Form use; both sides have it |  |
| Dreadful Wound 441809 | wrong amount or rate | bleed 441812 27.7k / 32.1k. Its effect 1 ("deals 4% less damage to you") did nothing useful: aura type 269 | **fixed here**: aura type 269 (core) |
| Killing Strikes 441824 | matches | 441825 32.83 / 2.98 a minute, 61.4% / 27.1% |  |
| Aggravate Wounds 441829 | not visible in logs | extends Dreadful Wound; script |  |
| Claw Rampage 441835 | not visible in logs | Ravage 441585 6.7 / 5.0 a minute holds it; script |  |
| Limb from Limb 1271540 | not visible in logs | code against tooltip: a Feral druid's auto attack has a 5% chance (Limb from Limb 1271540 raises it by its effect 0 percent) to make the next Ferocious Bite Ravage 441591 through Ravage 441585 |  |
| Twin Claw 1271635 | matches | 1271636 4.01 / 2.65 a minute, 40.3k / 51.0k |  |
| Predatory Swiftness 16974 | matches | 69369 45.77 / 9.18 a minute, 87.3% / 50.7% |  |
| Incapacitating Roar 99 | no effect in this content | 0.15 / 0 a minute: a stun the bot does not use |  |
| Tiger's Fury 5217 | matches | 5217 1.68 / 1.29 a minute, 41.9% / 29.7% |  |
| Omen of Clarity 16864 | matches | Clearcasting 135700 10.2 / 7.3 a minute |  |
| Frenzied Regeneration 22842 | matches | 22842 0.98 / 0.48 a minute, 4.8% / 1.9%; 22842 2.55 / 1.56 a minute, 142.5k / 133.3k |  |
| Survival Instincts 61336 | matches | 61336 0.22 / 0.56 a minute, 2.2% / 5.5% |  |
| Incarnation: Avatar of Ashamane 102543 | matches | 102543 28.8% / 29.2%. Marker 405069 (28.8% / 0) is cosmetic: the points come from 405189 13.5 / 7.6 |  |
| Skull Bash 106839 | matches | 1.71 / 0 a minute in boss encounters; 164 casts in the i1903dj archive as a whole |  |
| Stampeding Roar 106898 | no effect in this content | Stampeding Roar 77764 / 106898: movement only |  |
| Soul of the Forest 158476 | not visible in logs | Energy per finisher; script `spell_dru_soul_of_the_forest_feral` family |  |
| Primal Fury 159286 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Sabertooth 202031 | not visible in logs | the bite's bonus per bleed; Ferocious Bite 207k / 178k a hit |  |
| Moment of Clarity 236068 | matches | Clearcasting 135700 37.0% / 17.0% (31% alive) |  |
| Tiger Dash 252216 | matches | 252216 0.36 / 0.56 a minute, 3.0% / 4.4% |  |
| Feral Frenzy 274837 | not visible in logs | code against tooltip: 274837 - Feral Frenzy effect 1's periodic dummy aura on the druid: each tick strikes the enemy the spell was cast at with Feral Frenzy 274838 (a hit, a bleed and a combo point) |  |
| Primal Wrath 285381 | matches | 45.6k / 44.5k a hit | `../i1903ds` (Rip duration) |
| Well-Honed Instincts 377847 | not visible in logs | code against tooltip: 396425 - Well-Honed Instincts (Well-Honed Instincts 377847's effect 1 casts it below its health percent) casts Frenzied Regeneration 22842, at most once per 377847's effect 0 seconds |  |
| Lycara's Teachings 378988 | matches | 378990 94% / 55% (all of the time alive); 378989 is the no-form part |  |
| Taste for Blood 384665 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Sudden Ambush 384667 | matches | 1244483 18.7% / 3.9% (7% alive): follows the finishers cast |  |
| Pouncing Strikes 390772 | not visible in logs | code against tooltip: Pouncing Strikes 390772: a Shred cast from stealth deals effect 2 percent more damage, has double the critical strike chance and generates Improved Shred 343232's effect 0 more combo points |  |
| Rip and Tear 391347 | matches | Tear 391356 16.5k / 23.0k; 120 / 10 a minute follows the enemies bleeding |  |
| Ashamane's Guidance 391548 | not visible in logs | code against tooltip: 1301600 lasts effect 0 milliseconds (effect 1 with Ashamane's Guidance 391548) per combo point spent while it was up |  |
| Double-Clawed Rake 391700 | not visible in logs | code against tooltip: Double-Clawed Rake 391700: Rake's bleed 155722 also goes on effect 0 more enemies within 8 yd of the target, those without it first |  |
| Rampant Ferocity 391709 | matches | 391710 77.76 / 0.63 a minute, 63.9k / 96.7k |  |
| Tiger's Tenacity 391872 | matches | 391873 1.68 / 1.29 a minute, 18.6% / 13.4% |  |
| Frantic Momentum 391875 | matches | 391876 8.16 / 4.55 a minute, 56.9% / 33.3% |  |
| Circle of the Wild 474530 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Aessina's Renewal 474678 | matches | 474683 0.51 / 0.94 a minute, 115k / 127k |  |
| Lycara's Inspiration 1232897 | not visible in logs | code against tooltip: Lycara's Teachings 378988 (effect 0 percent critical strike) and Lycara's Inspiration 1232897 (378990's effect 1 percent Stamina) while in the form, through 378990 |  |
| Frantic Frenzy 1243807 | matches | 1243807 1.06 / 0.98 a minute, 2.6% / 2.5%; 1244079 75.36 / 9.68 a minute, 38.6k / 31.2k |  |
| Blood Spattered 1244532 | not visible in logs | code against tooltip: Taste for Blood 384665 (effect 1 percent more during Tiger's Fury), Blood Spattered 1244532 (effect 0 percent per enemy with the druid's Rip, up to effect 1, on the primary target) and Unseen Predator 1263657 |  |
| Heart of the Wild 1261867 | never happens | the reference uses it outside a form ten times: Wild Growth 48438 on the whole party, 350 heals of 72k median; ours never used the talent | **fixed here**: the no-form cast heals with 48438 at effect 3 (750%); new Feral row; the bot leaves its form for it |
| Gift of the Wild 1262034 | not visible in logs | Mark of the Wild on the druid; `spell_dru` script |  |
| Unseen Predator 1263660 | matches | Unseen Slash 1271863, Unseen Swipe 1263908 (more than 3 enemies), Unseen Predator's Craving 1263939 97.6% / 47.0% (86% alive) |  |

### Brewmaster

| entry | verdict | evidence: reference / ours | fix or owner |
|---|---|---|---|
| Flurry Strikes 450615 | no effect in this content | Shado-Pan's; the build is Master of Harmony |  |
| Meditative Focus 1271105 | not visible in logs | checked against client data and code | `../i1903ds` |
| Brewmaster Monk 137023 | not visible in logs | checked against client data and code | `../i1903ds` |
| Improved Vivify 231602 | no effect in this content | Invigorating Mists | `../i1903ds` |
| Brewmaster's Balance 245013 | not visible in logs | checked against client data and code | `../i1903ds` |
| Touch of Death 325095 | never happens | "reduces delayed Stagger damage by 200% of damage dealt" | i1903ei (Stagger) |
| Brewmaster Monk 462087 | not visible in logs | checked against client data and code | `../i1903ds` |
| Monk 462088 | not visible in logs | dummy; charge recovery by haste applied by the core |  |
| Brewmaster Monk 1256978 | no effect in this content | player-versus-player modifiers |  |
| Brewmaster Monk 1258153 | not visible in logs | checked against client data and code | `../i1903ds` |
| Transcendence 101643 | no effect in this content | movement |  |
| Ring of Peace 116844 | no effect in this content | 0.15 / 0 a minute, not cast by the bot |  |
| Blackout Combo 196736 | matches | 228563 23.83 / 16.87 a minute, 26.9% / 20.7% |  |
| Expeditious Fortification 388813 | not visible in logs | checked against client data and code | `../i1903ds` |
| Fortifying Brew 388917 | matches | cast 0.33 / 0.83 a minute |  |
| Spirit of the Ox 400629 | matches | inside the sphere rate of 124502 | `../i1903ds` added it |
| Transcendence: Linked Spirits 434774 | no effect in this content | movement |  |
| Peace and Prosperity 450448 | no effect in this content | Chi-Ji's part | `../i1903ds` |
| Bring Me Another 1265141 | matches | Empty Barrel 1265133 14.5 / 13.4 hits a minute; buff 1265307 is refreshed more often because ours casts Celestial Infusion and Fortifying Brew more |  |
| Manifestation 450875 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Endless Draught 450892 | not visible in logs | passive aura of a type the core applies |  |
| Dual Wield 124146 | not visible in logs | passive aura of a type the core applies |  |
| Expel Harm 322102 | matches | 322101 30.6k / 42.1k; cast 0.26 / 0.04 a minute |  |
| Celerity 115173 | not visible in logs | passive aura of a type the core applies |  |
| Spear Hand Strike 116705 | matches | 1.31 / 0 a minute in boss encounters; 217 casts in the i1903dj archive as a whole |  |
| Detox 218164 | matches | cast 0.11 / 2.75 a minute |  |
| Hasty Provocation 328670 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Ancient Arts 344359 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Improved Blackout Kick 383695 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Counterstrike 383785 | matches | 383800 60.2% / 71.1% |  |
| Shadowboxing Treads 387638 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Calming Presence 388664 | not visible in logs | passive aura of a type the core applies |  |
| Ferocity of Xuen 388674 | not visible in logs | passive aura of a type the core applies |  |
| Grace of the Crane 388811 | not visible in logs | passive aura of a type the core applies |  |
| Vivacious Vivification 388812 | no effect in this content | 392883 94.0% / 97.9%; Vivify is not cast | `../i1903ds` |
| Vigorous Expulsion 392900 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Pretense of Instability 393516 | matches | 393515 11.48 / 14.16 a minute, 81.1% / 94.8% |  |
| Fatal Touch 394123 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Dance of the Wind 414132 | not visible in logs | passive aura of a type the core applies |  |
| Lighter Than Air 449582 | no effect in this content | 449609 after a double jump: movement |  |
| Chi Proficiency 450426 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Martial Instincts 450427 | not visible in logs | passive aura of a type the core applies |  |
| Fast Feet 1261543 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Heart of the Ox 1263245 | not visible in logs | passive aura of a type the core applies |  |
| Stagger 115069 | matches | Elevated Stagger 1260619 is a marker | i1903ei (Stagger) |
| Paralysis 115078 | no effect in this content | crowd control |  |
| Aspect of Harmony 450508 | matches | 450521 60.9% / 67.5%, 450711 17.4% / 32.0%. Markers 450526 and 450531 (13.8% and 2.7%) are empty auras: cosmetic |  |
| Coalescence 450529 | matches | 1292919 3.6k / 8.0k a tick: the same vitality on fewer enemies |  |
| Purified Spirit 450867 | matches | 450820 9.3k / 22.3k: the unspent vitality on fewer enemies |  |
| Balanced Stratagem 450889 | matches | 451508 68.2% / 85.1%, 451514 27.6% / 43.3% |  |
| Way of a Thousand Strikes 450965 | not visible in logs | code against tooltip: effective healing; Way of a Thousand Strikes 450965 adds EFFECT_0 percent for Blackout Kick, Tiger Palm and Rising Sun Kick, Coalescence 450529 EFFECT_2 percent for all. While 450711 is up each hit draws |  |
| Clarity of Purpose 451017 | not visible in logs | code against tooltip: Clarity of Purpose 451017: Purifying Brew stores EFFECT_0 percent of attack power (with versatility) as vitality, as SimulationCraft's purifying_brew_t::execute (outside a draw, like all vitality gains) |  |
| Overwhelming Force 451024 | matches | 452333 87.13 / 27.76 a minute, 21.9k / 27.0k |  |
| Mantra of Purity 451036 | matches | 451253 7.98 / 10.83 a minute, 16.3% / 30.9% |  |
| Tiger's Vigor 451041 | no effect in this content | Tiger's Lust and Roll |  |
| Harmonic Surge 1270958 | matches | 1271011 55.46 / 12.72 a minute, 36.9k / 50.8k; 1271045 35.68 / 16.52 a minute, 9.6k / 10.4k |  |
| Potential Energy 1271048 | matches | 1270990 12.75 / 10.30 a minute, 60.8% / 72.9% |  |
| Mastery: Elusive Brawler 117906 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Celestial Fortune 216519 | matches | 216521 460.72 / 213.01 a minute, 8.5k / 9.8k |  |
| Breath of Fire 115181 | matches | burn 1.6k / 1.2k; "5% less damage to the Monk" came from the Stagger script | the core applies it now (aura type 269) and the script part is removed |
| Black Ox Brew 115399 | matches | cast 0.84 / 1.21 a minute |  |
| Tiger's Lust 116841 | no effect in this content | movement |  |
| Purifying Brew 119582 | matches | cast 7.98 / 10.83 a minute |  |
| Keg Smash 121253 | matches | 121253 56.88 / 18.44 a minute, 22.9k / 45.5k |  |
| Chi Burst 123986 | matches | 148135 6.74 / 0.73 a minute, 82.8k / 94.6k; 130654 3.50 / 1.38 a minute, 101.5k / 86.5k |  |
| Gift of the Ox 124502 | matches | 124507 42.0k / 36.7k. 178173 is the same heal from Expel Harm's spheres; ours heals each sphere when it appears |  |
| Invoke Niuzao, the Black Ox 132578 | no effect in this content | 0.47 / 0 casts a minute in boss encounters; Stomp 227291 hits in trash (1153 hits in i1903df, 933 in i1903dj). Oxen Fortitude 1242197 (Purifying Brew heals Niuzao, 0.6M-2.4M) never happens | exact change in "For other branches" |
| Special Delivery 196730 | matches | 196733 70.73 / 19.63 a minute, 12.5k / 12.1k |  |
| High Tolerance 196737 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Improved Touch of Death 322113 | matches | Touch of Death 0.40 / 0.02 a minute: needs an enemy under the monk's health | `../i1903ds` marks every such enemy |
| Shuffle 322120 | matches | 215479 0.33 / 2.06 a minute, 93.7% / 97.4% |  |
| Sal'salabim's Strength 383697 | not visible in logs | cooldown reset seen in Keg Smash 10.4 / 14.4 a minute |  |
| Gai Plin's Imperial Brew 383700 | wrong amount or rate | 383701 366k / 149k a Purifying Brew | i1903ei (Stagger amount) |
| Stormstout's Last Keg 383707 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Training of Niuzao 383714 | matches | 383733 1.06 / 33.83 a minute, 85.7% / 96.9% |  |
| Dragonfire Brew 383994 | matches | 387621 104.48 / 30.04 a minute, 5.1k / 4.3k |  |
| Anvil and Stave 386937 | no effect in this content | 386937 0.04 / 0.00 a minute, 100.0% / 0.0% |  |
| Elusive Footwork 387046 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Strength of Spirit 387276 | not visible in logs | code against tooltip: 322101 - Expel Harm: Strength of Spirit 387276 heals up to EFFECT_0 percent more by missing health |  |
| Quick Sip 388505 | not visible in logs | code against tooltip: Quick Sip 388505: every EFFECT_1 seconds of Shuffle gained purifies EFFECT_0 percent of the Stagger pool, as SimulationCraft's shuffle_t::trigger |  |
| Face Palm 389942 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Yu'lon's Grace 414131 | matches | 414143 5.65 / 5.26 a minute, 78.4% / 83.4% |  |
| Pressure Points 450432 | no effect in this content | Paralysis is not cast |  |
| Flow of Chi 450569 | matches | 450574, 450571 and 450572 are its three states; the log shows only the first |  |
| Elixir of Determination 455139 | matches | 455179 1.13 / 0.75 a minute; ours is up longer because the absorb lasts longer |  |
| Celestial Infusion 1241059 | matches | 1241059 5.68 / 3.34 a minute, 29.7% / 68.9% |  |
| Zen State 1241136 | not visible in logs | code against tooltip: Zen State 1241136 EFFECT_0 (a dummy aura): up to that percent more effective, by missing health |  |
| Vital Flame 1262659 | matches | 1263408 727.03 / 367.05 a minute, 3.2k / 4.4k |  |
| Chi Transfer 1272452 | matches | logged as 1272454; 819k / 417k follows Touch of Death's damage |  |

### Restoration

| entry | verdict | evidence: reference / ours | fix or owner |
|---|---|---|---|
| Surging Totem 455630 | matches | 444995 1.89 / 1.61 casts; Healing Rain 73921 13.8k / 12.1k | `../i1903dp` |
| Oversized Totems 445026 | not visible in logs | checked against client data and code | `../i1903dp` |
| Imbuement Mastery 445028 | not visible in logs | checked against client data and code | `../i1903dp` |
| Supportive Imbuements 445033 | never happens | 457496 100% / 0 in the archives | `../i1903dp` fixed it in this tree |
| Splitstream 445035 | not visible in logs | checked against client data and code | `../i1903dp` |
| Earthsurge 455590 | not visible in logs | checked against client data and code | `../i1903dp` |
| Totemic Momentum 1260644 | not visible in logs | checked against client data and code | `../i1903dp` |
| Restoration Shaman 137039 | not visible in logs | checked against client data and code | `../i1903dp` |
| Shaman 462106 | not visible in logs | aura type 320, no player-visible effect |  |
| Restoration Shaman 462110 | no effect in this content | a threat modifier of 0% | `../i1903dp` |
| Restoration Shaman 1256945 | no effect in this content | player-versus-player modifiers |  |
| Spiritwalker's Grace 79206 | matches | 79206 0.36 / 0.56 a minute, 9.1% / 12.5% |  |
| Capacitor Totem 192058 | no effect in this content | 0.04 / 0 a minute |  |
| Deluge 200076 | matches | marker 200075 | `../i1903dp` |
| Planes Traveler 381647 | no effect in this content | no effect outside delves |  |
| Brimming with Life 381689 | not visible in logs | Stamina percent, a core aura; Reincarnation is not used |  |
| Totemic Focus 382201 | not visible in logs | checked against client data and code | `../i1903dp` |
| Poison Cleansing Totem 383013 | no effect in this content | 0.07 / 0 a minute | `../i1903dp` |
| Spouting Spirits 462383 | matches | 462384 0.80 / 0.54 a minute, 124.0k / 102.6k |  |
| White Water 462587 | matches | critical heal 2.196x | `../i1903dp` |
| Enhanced Imbues 462796 | not visible in logs | checked against client data and code | `../i1903dp` |
| Jet Stream 462817 | not visible in logs | checked against client data and code | `../i1903dp` |
| Therazane's Resilience 1217622 | not visible in logs | checked against client data and code | `../i1903dp` |
| Quickstream 1253099 | not visible in logs | checked against client data and code | `../i1903dp` |
| Elemental Resistance 462368 | matches | 462568 on the party, uptime equal when alive |  |
| Elemental Attunement 1263288 | not visible in logs | passive aura of a type the core applies |  |
| Purge 370 | not visible in logs | passive aura of a type the core applies |  |
| Wind Shear 57994 | matches | 0.66 / 0 a minute in boss encounters; 50 casts in the i1903dj archive as a whole |  |
| Spirit Walk 58875 | no effect in this content | movement |  |
| Unleash Life 73685 | matches | 73685 1.17 / 1.13 a minute, 6.6% / 17.3%; 73685 0.91 / 1.13 a minute, 209.3k / 226.7k |  |
| Astral Shift 108271 | matches | 108271 0.29 / 0.67 a minute, 5.8% / 13.0% |  |
| Wind Rush Totem 192077 | no effect in this content | movement; Wind Rush 192082 |  |
| Graceful Spirit 192088 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Ancestral Vigor 207401 | matches | 207400 9.95 / 11.35 a minute, 70.6% / 65.6% |  |
| Echo of the Elements 333919 | not visible in logs | passive aura of a type the core applies |  |
| Refreshing Waters 378211 | not visible in logs | passive aura of a type the core applies |  |
| Elemental Warding 381650 | not visible in logs | passive aura of a type the core applies |  |
| Nature's Fury 381655 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Totemic Surge 381867 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Water Totem Mastery 382030 | not visible in logs | passive aura of a type the core applies |  |
| Ancestral Reach 382732 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Healing Stream Totem 392915 | matches | 52042 62.20 / 72.46 a minute, 18.6k / 15.3k |  |
| Healing Stream Totem 392916 | matches | 52042 62.20 / 72.46 a minute, 18.6k / 15.3k |  |
| First Ascendant 462440 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Instinctive Imbuements 1270350 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Spiritual Awakening 1270375 | not visible in logs | passive aura of a type the core applies |  |
| Earthen Accord 1271104 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Chain Heal 1064 | matches | 76k / 95k (no jump falls on a full-health ally in ours) |  |
| Call of the Ancestors 443450 | no effect in this content | Farseer; the build is Totemic |  |
| Tempest 454009 | no effect in this content | Elemental and Enhancement |  |
| Whirling Elements 445024 | not visible in logs | code against tooltip: 444995 - Surging Totem: Whirling Elements 445024 puts Whirling Air 453409 (and, for a healer, Whirling Earth 453406) on the shaman |  |
| Totemic Rebound 445025 | matches | 458357 14.0k / 15.8k |  |
| Amplification Core 445029 | matches | 456369 1.89 / 1.61 a minute, 79.0% / 58.9% |  |
| Wind Barrier 445031 | matches | 457387 1.86 / 1.67 a minute, 20.6% / 13.9% |  |
| Lively Totems 445034 | not visible in logs | code against tooltip: 445034 - Lively Totems |  |
| Primal Catalyst 1260874 | not visible in logs | code against tooltip: Primal Catalyst 1260874 puts Earthliving on a healed ally at its effect 1 chance |  |
| Mastery: Deep Healing 77226 | not visible in logs | code against tooltip: 77226 - Mastery: Deep Healing Undercurrent 382194: each of the shaman's Riptides active on a group member makes its heals effect 0's percent more effective (its rank curve: 0.5 / 1.0) |  |
| Lava Surge 77756 | matches | 77762 1.46 / 1.40 a minute |  |
| Earth Shield 974 | matches | 379 35.5k / 21.1k: no criticals in the archives | `../i1903dp` fixed the criticals in this tree |
| Resurgence 16196 | not visible in logs | mana; ours keeps its mana |  |
| Nature's Guardian 30884 | matches | 31616 450k / 460k |  |
| Lava Burst 51505 | matches | 285452 2.26 / 0.77 a minute, 163.4k / 119.5k |  |
| Tidal Waves 51564 | matches | 53390 5.5 / 5.8 a minute; ours spends the charges sooner |  |
| Riptide 61295 | matches | 61295 1.38 / 1.42 a minute, 36.5% / 29.8%; 61295 39.79 / 41.72 a minute, 29.0k / 29.4k |  |
| Healing Rain 73920 | matches | 1307888 1.89 / 3.32 a minute, 78.0% / 58.0%; 73921 124.66 / 76.63 a minute, 13.8k / 12.1k |  |
| Spirit Link Totem 98008 | matches | health is shared every second (`spell_sha_spirit_link`); the log shows it as 98021 damage and heal, ours changes health without a log line, and the 10% reduction 325174 is an aura of the totem |  |
| Healing Tide Totem 108280 | never happens | 114942 9.2 / 0 a minute at 72k in the archives | `../i1903dp` fixed it in this tree |
| Totemic Projection 108287 | matches | cast 1.35 / 0.56 a minute |  |
| Chain Lightning 188443 | matches | 188443 0.98 / 1.38 a minute, 88.0k / 79.6k |  |
| Torrent 200072 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Spirit Wolf 260878 | no effect in this content | Ghost Wolf movement |  |
| Nature's Swiftness 378081 | matches | 378081 0.77 / 1.00 a minute, 4.7% / 1.3% |  |
| Deeply Rooted Elements 378270 | matches | Ascendance 114052 0.44 / 0.40 a minute | `../i1903dp` |
| Acid Rain 378443 | matches | 378597 118.18 / 26.74 a minute, 21.5k / 22.1k |  |
| Earthen Harmony 382020 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Earthliving Weapon 382021 | wrong amount or rate | 382024 8.2k / 4.6k: no criticals in the archives | `../i1903dp` fixed it in this tree |
| Primal Tide Core 382045 | matches | extra Riptides 5 casts apart | `../i1903dp` |
| Ancestral Awakening 382309 | matches | 118k / 137k |  |
| Living Stream 382482 | not visible in logs | code against tooltip: Living Stream 382482: the totem heals for effect 0's percent more, decaying to nothing over the totem's duration (Stormstream Totem is the upgraded Healing Stream Totem) |  |
| Elemental Orbit 383010 | not visible in logs | code against tooltip: With Elemental Orbit 383010 the shaman's Earth Shield on itself is the second Elemental Shield 383648, beside Water Shield or Lightning Shield; Earth Shield 974 goes on the one other ally |  |
| Improved Purify Spirit 383016 | not visible in logs | code against tooltip: Improved Purify Spirit (383016, a dummy aura) gives them the cure's full dispel count |  |
| Tidewaters 462424 | wrong amount or rate | 462425 65k / 41k: no criticals in the archives | `../i1903dp` fixed it in this tree |
| Coalescing Water 470076 | matches | 470077 14.87 / 19.38 a minute, 53.5% / 49.9% |  |
| Stormstream Totem 1267120 | matches | 1267089 1.09 / 1.36 a minute, 9.2% / 2.9%; 1267745 42.20 / 37.67 a minute, 22.6k / 20.7k |  |

### Arms

| entry | verdict | evidence: reference / ours | fix or owner |
|---|---|---|---|
| Demolish 436358 | no effect in this content | Colossus tree | `../i1903dr` |
| Deadly Focus 1270718 | not visible in logs | checked against client data and code | `../i1903dr` |
| Arms Warrior 137049 | not visible in logs | checked against client data and code | `../i1903dr` |
| Arms Warrior 462115 | no effect in this content | zero amounts | `../i1903dr` |
| Warrior 462116 | no effect in this content | data only | `../i1903dr` |
| Arms Warrior 1256919 | no effect in this content | player-versus-player modifiers |  |
| Avatar 107574 | matches | 107574 0.84 / 0.73 a minute, 27.9% / 22.1% |  |
| Massacre 281001 | matches | Execute 260798 145k / 167k | i1903ej |
| Barbaric Training 383082 | not visible in logs | checked against client data and code | `../i1903dr` |
| Bloodletting 383154 | not visible in logs | checked against client data and code | `../i1903dr` |
| Impale 383430 | not visible in logs | checked against client data and code | `../i1903dr` |
| Battlefield Commander 424742 | not visible in logs | checked against client data and code | `../i1903dr` |
| Fearless 1271925 | no effect in this content | Berserker Rage | `../i1903dr` |
| Battle Stance 386164 | matches | 386164 0.91 / 0.56 a minute, 82.5% / 99.9% |  |
| Mastery: Master of Arms 1258398 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Spell Reflection 23920 | matches | 1.24 / 0 in these archives | `../i1903dr` (row on cooldown) |
| Double Time 103827 | not visible in logs | passive aura of a type the core applies |  |
| Die by the Sword 118038 | matches | 118038 0.44 / 0.56 a minute, 5.8% / 7.5% |  |
| Bounding Stride 202163 | matches | 202164 0.36 / 0.13 a minute, 1.8% / 0.5% |  |
| Leeching Strikes 382258 | matches | inside Leech 143924: ours logs every hit, retail sums |  |
| Fast Footwork 382260 | not visible in logs | passive aura of a type the core applies |  |
| Pain and Gain 382549 | never happens | 382551 2.37 / 0 a minute at 25k: the row in the world data accepted warrior spells only | **fixed here**: any damage taken |
| Overwhelming Rage 382767 | not visible in logs | passive aura of a type the core applies |  |
| Reinforced Plates 382939 | not visible in logs | passive aura of a type the core applies |  |
| Wild Strikes 382946 | wrong amount or rate | 392778 from auto-attack criticals; ours from any swing | **fixed here**: criticals only. **Lowers our haste** |
| Sharpened Blades 383341 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Improved Overpower 385571 | not visible in logs | Overpower | i1903ej |
| Executioner's Precision 386634 | matches | 386633 51.3% / 12.4%: Execute rate | i1903ej |
| Honed Reflexes 391271 | wrong amount or rate | 1271964 (5% more damage taken from the warrior) 33 applications for 33 interrupts; ours was applied by every ability, so it never fell off | **fixed here**: a successful interrupt only. **Lowers our damage** |
| Cruel Strikes 392777 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Strength of Arms 400803 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Resonant Voice 1243660 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Powerful Momentum 1261050 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Deep Wounds 1261060 | matches | 262115 114.13 / 24.65 a minute, 9.5k / 7.6k |  |
| Field Dressing 1271926 | not visible in logs | passive aura of a type the core applies |  |
| Defensive Stance 386208 | matches | 0.87 / 0 a minute in boss encounters; 125 casts in the i1903dj archive as a whole |  |
| Slayer's Dominance 444767 | matches | Slayer's Strike 445579 104k / 122k, 14.5 / 5.8 a minute on one enemy |  |
| Unhinged 386628 | no effect in this content | 386628 0.04 / 0.00 a minute, 100.0% / 0.0% |  |
| Imminent Demise 444769 | matches | 445606 8.53 / 3.19 a minute, 76.9% / 24.9% |  |
| Death Drive 444770 | matches | logged as 445630; 25.4k / 25.0k |  |
| Show No Mercy 444771 | not visible in logs | code against tooltip: stack) belong to Show No Mercy 444771 and are zero without it (SimulationCraft parses them only with the talent) |  |
| Overwhelming Blades 444772 | not visible in logs | code against tooltip: Overwhelming Blades 444772 (Slayer): "Each strike of Bladestorm applies Overwhelmed to all enemies affected, increasing damage you deal to them by $445836s1% for $445836d, max $445836u stacks." The talent is a |  |
| Opportunist 444774 | matches | 456120 8.49 / 4.51 a minute, 35.1% / 31.3% |  |
| Reap the Storm 444775 | matches | 446005 57.07 / 3.78 a minute, 86.0k / 111.9k |  |
| Relentless Pursuit 444776 | matches | 446044 0.91 / 1.19 a minute, 4.6% / 5.7% |  |
| Culling Cyclone 444778 | not visible in logs | code against tooltip: Culling Cyclone 444778 (Slayer): "Each strike of Bladestorm deals an additional $s1% damage evenly split across all targets." Each target's hit gains the percent divided by the strike's target count |  |
| Slayer's Malice 444779 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Unrelenting Onslaught 444780 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Violent Euphoria 1270717 | matches | 1270731 1.86 / 0.90 a minute, 24.8% / 11.6% |  |
| Seasoned Soldier 279423 | not visible in logs | core: Unit.cpp |  |
| Rend 772 | matches | 388539 134.54 / 16.69 a minute, 6.8k / 6.4k |  |
| Cleave 845 | matches | 845 63.26 / 4.03 a minute, 52.1k / 46.1k |  |
| Heroic Leap 6544 | matches | 52174 0.69 / 0.02 a minute, 2.0k / 2.4k |  |
| Overpower 7384 | matches | 134k / 161k | i1903ej |
| Mortal Strike 12294 | matches | 12294 16.91 / 8.64 a minute, 125.4k / 122.4k |  |
| Sudden Death 29725 | matches | 52437 8.8 / 4.2 a minute | i1903ej |
| Second Wind 29838 | matches | 202147 2.5 / 1.5; 458245 28.8k / 37.0k. The display aura of ours stays, the heal stops at 35% health |  |
| Shockwave 46968 | no effect in this content | 0.04 / 0 a minute |  |
| Rallying Cry 97462 | matches | 97463 0.26 / 0.31 a minute, 6.6% / 5.9% |  |
| Storm Bolt 107570 | no effect in this content | 0.26 / 0 a minute |  |
| Anger Management 152278 | matches | Colossus Smash every 29-32 s | `../i1903dr` fixed it in this tree |
| Colossus Smash 167105 | matches | 27.7k / 39.8k on one enemy; debuffs on enemies are not in our telemetry |  |
| Tactician 184783 | matches | 199854 8.5 / 4.5 | i1903ej |
| Impending Victory 202168 | matches | 202168 0.15 / 0.92 a minute, 5.9k / 9.8k; 202166 0.07 / 0.67 a minute, 372.7k / 339.3k |  |
| Fervor of Battle 202316 | not visible in logs | code against tooltip: 845 - Cleave: Fervor of Battle 202316 - "If Cleave or Whirlwind hits $s1 or more targets you also Slam your primary target. This Slam deals $s2% additional damage." |  |
| Bladestorm 227847 | matches | 446035 1.86 / 0.98 a minute, 13.5% / 8.9%; 50622 125.25 / 8.59 a minute, 39.4k / 67.4k |  |
| Dreadnaught 262150 | matches | 315961 35.6k / 58.0k on one enemy |  |
| War Machine 262231 | matches | 262232 on a kill: one boss per encounter |  |
| Improved Execute 316405 | not visible in logs | Execute | i1903ej |
| Collateral Damage 334779 | matches | 334783 60.6% / 4.6%: needs a second enemy |  |
| Fueled by Violence 383103 | matches | 16.0 / 16.9 a minute; 41k / 6.9k follows Rend and Deep Wounds on many enemies |  |
| Armored to the Teeth 384124 | not visible in logs | code against tooltip: 384124 - Armored to the Teeth Strength equal to a percent of armor: effect 1's percent, Protection effect 2's; effect 1 ticks every second to follow armor changes |  |
| Critical Thinking 389306 | not visible in logs | Rage refund | i1903ej |
| Frothing Berserker 392792 | not visible in logs | Rage | i1903ej |
| Broad Strokes 1261049 | not visible in logs | code against tooltip: Broad Strokes 1261049: "Colossus Smash grants $s1 stacks of Sweeping Strikes." |  |
| Tactical Edge 1261051 | not visible in logs | code against tooltip: Tactical Edge 1261051: "Colossus Smash immediately grants $s1 use of Sudden Death." |  |
| Mortal Wounds 1261062 | matches | healing received debuff 115804 |  |
| Master of Warfare 1269307 | matches | 1269394 6.01 / 1.94 a minute, 93.8% / 29.3%; 1269391 5.98 / 2.96 a minute, 24.3% / 19.4% |  |
| Stance Mastery 1280961 | not visible in logs | code against tooltip: Defensive Stance takes effect 5 percent off a hit worth effect 4 percent of maximum health |  |

### Outlaw

| entry | verdict | evidence: reference / ours | fix or owner |
|---|---|---|---|
| Hand of Fate 452536 | no effect in this content | Fatebound; the build is Trickster |  |
| Deathstalker's Mark 457052 | no effect in this content | Deathstalker's |  |
| Smoke 441247 | never happens | "5% reduced damage from Fazed targets": Fazed 441224 effect 2 is aura type 269 | **fixed here**: aura type 269 (core) |
| Surprising Strikes 441273 | not visible in logs | Flawless Form and Fazed modifiers | `../i1903dr` |
| Nimble Flurry 441367 | not visible in logs | Flawless Form's Blade Flurry bonus | `../i1903dr` |
| So Tricky 441403 | matches | the redirect is registered for good; markers 59628 (94% / 0) and 1224098 differ because 1224098 has no aura script: cosmetic |  |
| Hoodwink 1276626 | not visible in logs | Fazed modifiers | `../i1903dr` |
| Flashing Steel 1276630 | not visible in logs | checked against client data and code | `../i1903dr` |
| Clever Combatant 1276679 | not visible in logs | checked against client data and code | `../i1903dr` |
| Outlaw Rogue 137036 | not visible in logs | checked against client data and code | `../i1903dr` |
| Rogue 462103 | not visible in logs | label 640 modifier for other content; label 3959 is equipment spells |  |
| Outlaw Rogue 462104 | not visible in logs | label 3959 is equipment spells |  |
| Outlaw Rogue 1256947 | no effect in this content | player-versus-player modifiers |  |
| Deeper Stratagem 193531 | not visible in logs | maximum and additional combo points: the core power cost code reads the aura; finisher bonus by class mask |  |
| Alacrity 193539 | matches | 3% haste | `../i1903dr` fixed it in this tree |
| Quick Draw 196938 | not visible in logs | checked against client data and code | `../i1903dr` |
| Deadly Precision 381542 | not visible in logs | checked against client data and code | `../i1903dr` |
| Fan the Hammer 381846 | not visible in logs | checked against client data and code | `../i1903dr` |
| Combat Stamina 381877 | not visible in logs | Stamina percent, a core aura; the dummy effect is tooltip text |  |
| Deft Maneuvers 381878 | matches | 429951 56k / 45k |  |
| Devious Stratagem 394321 | not visible in logs | checked against client data and code | `../i1903dr` |
| Thistle Tea 469779 | not visible in logs | checked against client data and code | `../i1903dr` |
| Dragon-Bone Dice 1259481 | matches | Triple Threat 42.8% / 22.8% (42% alive) | `../i1903dr` |
| Thousand Cuts 441346 | never happens | Unseen Blade 441144 10.2 / 4.9 a minute; 4.5 procs a minute with haste (SimulationCraft `thousand_cuts_cb_t`) | **fixed here**: an auto-attack during Slice and Dice ends Unseen Blade's cooldown 459485 |
| Gouge 1776 | no effect in this content | 0.04 / 0 a minute |  |
| Evasion 5277 | matches | 5277 0.22 / 0.56 a minute, 3.6% / 9.1% |  |
| Vigor 14983 | not visible in logs | passive aura of a type the core applies |  |
| Cloak of Shadows 31224 | matches | 31224 0.22 / 0.56 a minute, 1.8% / 4.6% |  |
| Fatal Flourish 35551 | matches | off-hand swings, Pistol Shot, Main Gauche | `../i1903dr` fixed it in this tree |
| Combat Potency 61329 | not visible in logs | passive aura of a type the core applies |  |
| Elusiveness 79008 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Iron Stomach 193546 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Improved Sprint 231691 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Deadened Nerves 231719 | not visible in logs | passive aura of a type the core applies |  |
| Loaded Dice 256170 | wrong amount or rate | 256171 1.75 applications a minute, one per Adrenaline Rush / 9.1 for 1.17 Adrenaline Rush | **fixed here**: Adrenaline Rush only. **Every Roll the Bones was improved before** |
| Nimble Fingers 378427 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Master Poisoner 378436 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Fleet Footed 378813 | not visible in logs | passive aura of a type the core applies |  |
| Recuperator 378996 | never happens | 426605 13.6 / 0 a minute at 10.3k (1% of maximum health every 3 s) | **fixed here**: the heal runs while Slice and Dice does |
| Virulent Poisons 381543 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Thief's Versatility 381619 | not visible in logs | passive aura of a type the core applies |  |
| Tight Spender 381621 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Atrophic Poison 381637 | matches | ours keeps Atrophic Poison up; the reference uses another |  |
| Thrill Seeking 394931 | not visible in logs | passive aura of a type the core applies |  |
| Graceful Guile 423647 | not visible in logs | passive aura of a type the core applies |  |
| Featherfoot 423683 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Precision Shot 428377 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Acrobatic Strikes 455143 | matches | 455144 86.5% / 50.3% (92% alive) |  |
| Menacing Rush 1256630 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Grand Melee 1259469 | not visible in logs | inside Blade Flurry 22482 |  |
| Fast Action 1259480 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Expert Duelist 1259498 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Crescendo of Violence 1259499 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Quick Fingers 1267210 | not visible in logs | passive aura of a type the core applies |  |
| Deep Cuts 1267216 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Blind 2094 | no effect in this content | crowd control |  |
| Unseen Blade 441146 | wrong amount or rate | 54.6k / 48.0k, 10.2 / 4.9 a minute | see Thousand Cuts 441346 |
| Devious Distractions 441263 | not visible in logs | script |  |
| Disorienting Strikes 441274 | not visible in logs | free Unseen Blades after Killing Spree; script |  |
| Flawless Form 441321 | matches | 441326 21.32 / 10.95 a minute, 86.9% / 44.5% |  |
| Coup de Grace 441423 | matches | three strikes 49k, 46k, 90k / 40k, 45k, 82k |  |
| Cloud Cover 441429 | never happens | 441640 34.1% / 0 in the archives | `../i1903dr` fixed it in this tree |
| Cut to the Chase 51667 | matches | Slice and Dice 99.0% / 50.4% (92% alive) |  |
| Mastery: Main Gauche 76806 | matches | Main Gauche 86392 35.2k / 31.4k, 38.7 / 26.1 a minute |  |
| Restless Blades 79096 | matches |  | `../i1903dr` |
| Shiv 5938 | no effect in this content | 0.15 / 0 a minute |  |
| Adrenaline Rush 13750 | matches | 13750 1.71 / 1.17 a minute, 42.4% / 27.5% |  |
| Ruthlessness 14161 | matches |  | `../i1903dr` |
| Killing Spree 51690 | wrong amount or rate | 74.8k / 50.3k a strike, 0.67 where Sinister Strike is 0.75 and Dispatch 0.90 | `../i1903dr` hasted it and moved it into Adrenaline Rush; measure again |
| Tricks of the Trade 57934 | matches | as So Tricky 441403 |  |
| Blade Rush 271877 | matches | 271896 3.35 / 2.34 a minute, 27.8% / 18.1%; 271881 23.25 / 2.71 a minute, 85.8k / 93.5k |  |
| Dancing Steel 272026 | matches | Blade Flurry 22482 15.9k / 17.2k |  |
| Opportunity 279876 | matches | 195627 18.8 / 5.6 applications a minute. Its action-bar effect also lands on party members: no effect |  |
| Leeching Poison 280716 | matches | 108211 up in ours |  |
| Ace Up Your Sleeve 381828 | not visible in logs | Between the Eyes resets |  |
| Sleight of Hand 381839 | not visible in logs | Roll the Bones results; Jackpot 33.0% / 15.6% (28% alive) |  |
| Swift Slasher 381988 | not visible in logs | spell modifier: its class mask or label reaches the player's spells |  |
| Keep It Rolling 381989 | matches | cast 0.77 / 0.50 a minute |  |
| Improved Adrenaline Rush 395422 | not visible in logs | code against tooltip: Improved Adrenaline Rush 395422: fills the combo points. Supercharger 470347: supercharges its EFFECT_0 combo points |  |
| Supercharger 470347 | matches | supercharged points | `../i1903dr` |
| Forced Induction 470668 | matches |  | `../i1903dr` |
| Gravedigger 1265863 | matches | Palmed Bullets 1265931 9.1 / 4.7 a minute, 1265935 1.42 / 0.60 | `../i1903dr` |
| Danger Sense 1267220 | not visible in logs | code against tooltip: 1267220 - Danger Sense EFFECT_1 percent of the hits taken are reduced by EFFECT_2 percent |  |
| Preparation 1277933 | matches | cast 0.26 / 0.46 a minute |  |

### Equipment

| worn by | effect | verdict | evidence: reference / ours | fix or owner |
|---|---|---|---|---|
| all five | Rune of Unleashed Fire 1279599, healing 1263002 | wrong amount or rate | 12.5-12.9k / 48.0-49.4k | **fixed here**: base value 2051 instead of 6153, a third. **Lowers our healing** |
| all five | Rune of Self-Mending 1279603, 1287908 | wrong amount or rate | 8.3-10.3k / 33.7-37.3k | **fixed here**: same |
| all five | Rune of Lingering 1287555, healing 1287665 | wrong amount or rate | 0.78-0.82k / 2.43k | **fixed here**: same |
| all five | Rune of Unleashed Fire damage 1286970, Rune of Lingering damage 1287663 | matches | 5.8-6.2k / 7.0-8.1k; 361-390 / 378-397 |  |
| all five | Rune of Critical Power 1287772, of the Versatile Warrior 1287770, of Burning Haste 1287774 | matches | 79-82% / 40-89%, equal when alive |  |
| all five | Twisted Horror's Tendril 281215: Devastating Power 1310414, Void Eruption 1310209 | matches | 92-95% / 47-100% (86-100% alive); 5.2-9.4k / 6.1-11.0k |  |
| all five | Halazzi's, Nalorakk's, Jan'alai's, Akil'zon's Rite 1297663, 1297665, 1297655, 1297664 (weapon enchants) | matches | the four together within 20% of the reference's uptime alive; data-driven, no script needed |  |
| all five | Arcanoweave Insight 1229746 | matches | 63-73% / 40-76% (75-85% alive) |  |
| all five | Venomcursed Ascendance 1317581, Haste 1307927, Mastery 1307922, Critical Strike 1307910 | matches | 32-40% / 20-42%; the source is the set bonus proc in the client data, no script needed |  |
| Feral, Brewmaster | Voracious Heart of Ula'tek 270175: 1297761, Devour Morsel 1305374, Devoured Strength 1305376 | matches | 19.4% and 18.1% / 20.6% and 28.7%; 18.4k and 15.3k / 21.0k and 15.7k |  |
| Feral, Brewmaster, Arms | Band of the Swarmcaller 281029, Acidbrood Scourge 1310088 | matches | 8.1-10.2k / 8.8-12.3k; hits follow the enemies nearby |  |
| Feral | set 2057: 2 pieces 1296605 (Halazzi's Fury 1301600), 4 pieces 1296606 | matches | 0.55 / 0.56 a minute; 55.6% / 22.4%, the reference extends it over consecutive kills |  |
| Brewmaster | set 2061: 1296617 (Hot Potato 1301477), 1296618 (Fiery Shrapnel 1301619, Aflame 1301418) | matches | 57.8% / 55.8%; 3.8k / 6.1k and 3.2k / 2.7k |  |
| Brewmaster | Aqirbane Reliquary 268265 | not visible in logs | stats |  |
| Restoration | set 2065: 2 pieces 1296629 (Healing Rain 1307888 and 73921) | matches | inside Healing Rain 73921, 125 / 77 heals a minute |  |
| Restoration | set 2065: 4 pieces 1296630 (Condensation 1300642) | matches | one shield a Healing Rain pulse on an ally without one; 29 / 13 a minute for the party with less rain uptime in ours |  |
| Restoration | Soulcoiler Ritual Vessel 270162: 1291894, Soulcoil Barrier 1307578 | never happens | 0.44 / 0 a minute | i1903eb |
| Restoration | Jan'thrazet 271092: Soul Fang Alacrity 1305360 | matches | 46.1% / 43.2% |  |
| Arms | set 1296643 (Concussive Slam 1300660), 1296644 (Winding Up 1300670) | matches | 15.7k / 22.5k on one enemy; 62.3% / 24.7% (52% alive) |  |
| Arms, Outlaw | Zul'jin's Guillotine Technique 270173 with Bite of Zul'jan: Perfected Guillotine 1306624 | matches | the second enemy is struck: in the i1903dj archive 1000 of 2939 hits come 0.75-1.25 s after a hit on another enemy. Both strikes are together in the reference: cosmetic. 130-137k / 92-105k: the trinket grows with missing health |  |
| Arms, Outlaw | Venomfang 1306635, Venomfang Burst 1306639 (Maze-roa 268213) | matches | 2.3k and 2.7k / 2.4k and 3.8k; 4.4k and 5.3k / 4.6k and 5.8k |  |
| Arms | Band of the Amani Warlord 273792 | not visible in logs | stats |  |
| Outlaw | Chosen Bloodslayer: 2 pieces 1296588, 4 pieces (Fang Strike 1301405) | matches | 2.44 / 2.00 a minute | `../i1903dr` |
| Outlaw | Zatha'tek 271093: Breath of Corruption 1305395 | matches | 37.9k / 43.1k, 3.5 / 2.6 a minute |  |
| all five | Leech 143924 | matches | retail sums the hits, ours logs each |  |
| all five | flasks, food, potions, weapon oils | not visible in logs |  | i1903ei |
| party | Soulcoil Barrier, Spirit of Hunger | not visible in logs |  | i1903eb, i1903dy |
