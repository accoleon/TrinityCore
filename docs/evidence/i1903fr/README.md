# i1903fr: defensives that did nothing or a wrong amount (item 1903)

Base: 52afad5978f (`slice/i1903ea`, twelfth round) merged with 46e33e1dc0b (`slice/i1903fm`). No party ran. Single spells were cast by
bots staged alone (`specs.stage`: one bot for each spec but Brewmaster; `brewmaster.stage`: the reference Brewmaster).

## Fortifying Brew

The three logged +24 Brewmasters (`fortifying-brew-logs.txt`), 32 casts:

| | retail | ours before | ours now |
|---|---|---|---|
| maximum health | x1.2000 | nothing | x1.200 (1330960 to 1597152) |
| current health at the cast | +20% of maximum, a fixed amount, not in proportion | nothing | +266192 at 50% health |
| at the end | the same amount is taken back | nothing | as retail: aura 34's handler takes back what it gave (code; the read shows only that the aura and the maximum health are gone) |
| a hit, over its size before the member | x0.77-0.83 by source, middle 0.80 | x1.00 (i1903fm) | -20% in the aura; training dummy swings x0.83 (3 against 13 swings, `dummy-hits.txt`) |
| Stagger | rating x0.9-1.2, no gain | nothing | no gain without 322960 |

- `spell_monk_fortifying_brew` casts 120954. `spell_monk_fortifying_brew_aura` fills health and damage taken from 115203's two amounts, so Ironshell
  Brew 388814 counts (a Mistweaver with it: x1.30). Both need the talent 388917, as the tooltip says.
- Stagger comes from Determination 322960 by the client data's label modifier (+50% rating). Our build lacks it and it was not cast here.
- 120954 also carries an absorb of 0. The script keeps the aura when that absorb is asked, or the first hit would remove the brew.
- No script in upstream TrinityCore. Two third-party cores cast 120954 but fill no amount.
- `BotDefensiveAura::Of` names the aura that stands for 115203, 61336 (50322) and 97462 (97463). The external orders, the defensive orders,
  the timeline's claims and the cast check read it. The monk rows ask `has_aura(120954)`. `BotTankOrders` and `BotCooldownPlanner` name no
  defensive spell and needed no change.

## The list: what was wrong

How it was found: `readers/inventory.py` takes the 546 spells the native rotations cast; `readers/suspect.py` names those whose tooltip promises a
reduction, absorb, heal, health or avoidance that no effect gives (`tooltip-suspects.txt`); the doubtful ones were read in the code or cast from
the console (`console-casts.txt`, on the fixed builds `console-after.txt`); then the scripts that fail to load were read from the boot log.

| spell | specs | tooltip | ours before | ours now | proof |
|---|---|---|---|---|---|
| Fortifying Brew 115203 | 268, 269, 270 | above | nothing | above | logs, console |
| Rallying Cry 97462 | 71, 72, 73 | 10% health, half more outside a raid | 12% with Battlefield Commander | 17% in a party, 12% in a raid | logs: x1.17 on all three tanks; console 158266 of 930980 |
| Anti-Magic Zone 51052 | 250, 251, 252 | -15% magic damage inside | nothing: the area trigger had no action | aura 145629, -15 | console |
| Prismatic Barrier 235450 | 62 | absorb, $s2% of maximum health | absorb 0: the script asked for an effect that is gone and did not load | 293612 of 855320 | console |
| Blazing Barrier 235313 | 63 | the same | 23786 (7 x spell power) | 271262 of 828000 | console |
| Darkness 196718 | 577, 581 | 15% to avoid, doubled outside a raid | 15% everywhere | 30% outside a raid | code; aura read, chance not measured |
| Sentinel 389539 | 66 | 15 stacks of +1% health and -2% damage, falling after a delay | 1 stack | 15 stacks (+15%, -30%), 10 left after about 8 s | console |

The barriers' share and Versatility factor are inferred: the client data holds the formula `$s2/100*$MHP*(1+versatility)`, but its link to these spells was not read.

## Read and right

| spec | spells (amount read) |
|---|---|
| Restoration Shaman | Astral Shift -40 (archives x0.601); Spirit Link -15 with its talent (x0.79 on 39 hits, x0.854 on 502) |
| Arms | Die by the Sword -30 and 100% parry (x0.66, 27 hits); Defensive Stance -15 (x0.76, 111 hits); Spell Reflection |
| Feral | Barkskin -30 (x0.67, 94 hits); Survival Instincts -60 with its talent (x0.52, 32 hits: too few to tell) |
| Outlaw | Feint -40 area (-20 to all with the talent in the archives), Evasion, Cloak of Shadows, Crimson Vial 6% a tick |
| Brewmaster | Celestial Infusion 438266 absorb for 30% of a hit; Expel Harm heals |
| others | Icebound Fortitude, Shield Wall, Enraged Regeneration, Divine Protection, Ardent Defender, Guardian of Ancient Kings, Shield of the Righteous (needs an enemy), Survival of the Fittest, Aspect of the Turtle, Exhilaration, Ice Barrier, Ice Block, Unending Resolve, Pain Suppression, Guardian Spirit, Power Word: Barrier, Fade, Life Cocoon, Ironbark, Metamorphosis, Demon Spikes, Obsidian Scales, Zephyr, Time Dilation |

`archive-ratios.txt` compares hits of one run and source that differ in one aura (`readers/ratio.py`). Two small reductions do not show in it:
Avatar -3 (x1.015, 114 hits) and Flow of Chi -5 (x1.020, 1525 hits). Both are ordinary damage taken auras; Flow of Chi stands at low health, when
hits are larger. This was not looked into. The passive talents of the five builds were not gone through again: `../i1903el` did.

## The tank's replay

`readers/sim.py`, `readers/brew_real.py`, output `replay-brew.txt`. It is i1903fd's replay with the brew's health taken back at the end. "Before" gives the
brew neither reduction nor health; i1903fm's figures (8 and 21) still gave the health. Deaths:

| | dd-dn, healer in reach | dd-dn, as logged | dj, in reach | dj, as logged | logged tanks |
|---|---|---|---|---|---|
| before: no effect | 8 | 24 | 23 | 24 | 2, 1, 0 |
| real, row at 50% | 4 | 18 | 13 | 16 | 2, 1, 0 |
| real, 35% | 5 | 15 | 11 | 13 | 1, 1, 0 |
| **real, 40% (now)** | **3** | **15** | **13** | **13** | 1, 1, 0 |
| real, 60% | 5 | 20 | 19 | 20 | 2, 1, 0 |
| real, 3 attackers, any health | 6 | 22 | 23 | 24 | 0, 1, 0 |

- **The row outside a gather now asks for 40% health.** 40% is no worse than 50% in any column; 35% is one death worse in the first. 35% and 40%
  give the same total (44), so the choice between them is not settled by this. Twelve rules were tried on the same archives.
- The logged Brewmasters mostly press it at 0.4-0.97 of their health. The reference tank lives in the replay only under "3 attackers", the
  worst rule for ours. The rule fits our tanks' damage, not theirs.

## The healer's replay

i1903es's replay through i1903fm's `potion.py` gives the same output as before: 52 and 2 deaths left. Nothing the healer casts changed size.
Rallying Cry is the one change that reaches the healer, and that replay does not model it. `rallying-cry-deaths.txt` counts it apart: 56 of the 200
healer deaths by a hit came within 10 s of the cast, and in 17 the last hit was larger than the health left by less than the added 5% of maximum
health. That is an upper bound: the next hit is not looked at, nor whether the healer was in the cry's range.

## Left

- **Rewind 363534** (Preservation): heals its spell power part only, not the 30% of the damage taken in the last 5 s. Needs a record
  of the damage each member took in that time; how Death Strike reads its own was not looked at.
- **Sentinel**: Holy Power spent does not delay the loss of stacks.
- **Mantra of Tenacity 451029**: no Chi Cocoon (Brewmaster), no Stagger (Mistweaver). Not in our build.
- **Desperate Prayer 19236**: the heal is 25% of the raised maximum health, and the Holy bot got more (69% of maximum in one cast). Not checked against a log.
- Talent scripts of defensive or healing spells that still do not load: `spell_pri_crystalline_reflection` (17), `spell_dru_inner_peace` (740),
  `spell_evo_call_of_ysera` (361195).
- Not cast by any native row, with dummy effects and no script: Touch of Karma, Dampen Harm, Tombstone, Renewing Blaze, Earth Elemental. A row for one of them
  needs its script first.
- Not read back, because the cast was refused (form, power or target): Ironfur, Frenzied Regeneration's cast, Ignore Pain, Fiery Brand, Death Strike,
  Victory Rush, Impending Victory, Lay on Hands, Blessing of Sacrifice. The other direct heals were read only as data.

## Checks

`checks.txt`: build and boot at 2bebcaac4ba; offline tests 744887 assertions in 512 cases, with 2 new (`[BotDefensiveAura]`); failed `Validate()` 53 to 52
(Prismatic Barrier's is gone); no new kind of DBErrors line (four waypoint lines differ only in the creature's counter); SQL check ok;
`bot-state-teardown` 0 findings; the 40 staged bots are deleted.

## For the next combined party run

`NEW` = the run's unpacked `bots-events.sqlite`, extracted with `../i1903fm/readers/extract.py NEW <file>`; readers in `readers/`.

| number | command | before | expected |
|---|---|---|---|
| hits under Fortifying Brew over those without | `../i1903fm/readers/brew.py NEW`, 5th column | 1.00 | 0.80 |
| the aura named on hits | `ratio.py NEW`, row `tank 120954 -20` | absent | present, about 0.8 |
| maximum health under Rallying Cry | `max_hp` of `Combat.damage.taken` within 10 s of 97462 | x1.12 | x1.17 |
| health at Fortifying Brew outside a gather | i1903fd's `plan_ref.py` | median 98% | 40% or less, unless one ability is deadly |
| Fortifying Brew and Rallying Cry as `cast_unverified` | `rotation` events with spell 115203, 97462 | nearly all | nearly none |
| tank deaths | i1903fd's `deaths.py NEW` | 88 in 108 tanks, 41 in 45 | lower |

## Merge notes

- `2026_12_21_22_world_defensive_cooldowns.sql` is this branch's world id. The rotation SQL is generated: run `compile_dsl.py --migration` after a merge.
- A row that asks whether Fortifying Brew stands uses 120954; an offline test refuses `has_aura(115203)` and `has_aura(97462)`.
- i1903fm's table says `brew.py` reads 1.00 "until 120954 is applied": it is applied from here on.
