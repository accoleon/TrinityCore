# i1903fw: enrage dispels, Cloak of Shadows and periodic-damage defensives for every spec (item 1903)

Offline run on `slice/i1903ea` 22c3b493b8c. No party was staged: nothing here is measured in a run.

## Enrage dispels

Player spells with a dispel effect of type Enrage (`SpellEffect` Effect 38, `EffectMiscValue1` 9):

| spec | spell | source of its data (DB2) | row | place |
|---|---|---|---|---|
| Balance 102, Guardian 104, Restoration 105 (Feral 103 had it) | Soothe 2908 | class talent (`TraitDefinition` 108312); 40 yd, 1.12% mana, 10 s, 1.5 s global cooldown; Cat and Bear Form lift the form restriction (aura 275 of 768 and 5487 covers its class mask) | `soothe_enrage`; 105 `soothe_enrage_healer` | 102 after Barkskin; 104 after Ironfur; 105 after Nature's Cure |
| Assassination 259, Subtlety 261 (Outlaw 260 had it) | Shiv 5938 | class talent (`TraitDefinition` 117635); melee, 30 Energy, no cooldown | `soothe_enrage` | after the defensives |
| Beast Mastery 253, Marksmanship 254, Survival 255 | Tranquilizing Shot 19801 | class talent (`TraitDefinition` 140467); 40 yd, no cost, 10 s; missile at 80 yd/s | `soothe_enrage` | after Exhilaration |
| Brewmaster 268, Windwalker 269, Mistweaver 270 | Paralysis 115078, needs Pressure Points 450432 (`spell_monk_pressure_points` removes the dispel effect without it) | talents 129770 and 129769; 20 yd, 45 s | `soothe_enrage_talent`; 270 `soothe_enrage_healer` | 268 ahead of the first damage row; 269 after Fortifying Brew; 270 after Detox |
| Devastation 1467, Preservation 1468, Augmentation 1473 | Oppressing Roar 372048, needs Overawe 374346 (overrides it with 406971, which carries the dispel) | talents 92697 and 92689; 30 yd cone, 90 s with Overawe | own row, `target_distance <= 25`, victim only | after Obsidian Scales; 1468 after Naturalize |

A healer's row asks that no member is endangered, with the condition of the Restoration Shaman rows (`projected_hp_pct`
and `hp_pct` within 40 yd).

Left out: 455636 (Soothe copy), 455641 (Tranquilizing Shot copy), 55625, 1267019 and Exorcise 442179 have no
`TraitDefinition`, `SkillLineAbility` or `SpecializationSpells` row found for a player to learn them by. 457389 is the spell
Pressure Points fires, not a button.

Nothing was measured: whether a bot's talent build holds these talents is the stage's, and every row asks `knows()`.
i1903fd's replay found no gain from Paralysis; its incapacitate ends at the next damage.

## Two members on one enrage (open)

Nothing coordinates the kits. `BotDispelPlanner` plans only harmful auras on party members (health projection, healer-first
wait, `DispelClaimed` and the order executor all take a player bearer), so serving an enemy's aura is not a compact change.

- Soothe, Shiv and Paralysis have no missile speed, so the aura is gone inside the cast and a later bot's `dispellable(9)`
  reads false.
- Tranquilizing Shot flies at 80 yd/s: for up to 0.5 s a second Hunter, or another dispeller, can spend on the same
  enrage.
- Proposal: an enemy need in the dispel lane (the bearer is a creature, the candidates are the rows of
  `soothe_enrage*`, ordered by shortest cooldown left, a healer last), with the kits' walk skipping a claimed bearer as
  `DispelClaimed` does for a member. A smaller step: a gate reading any party member's dispel in flight at the target.

## Cloak of Shadows

`259_assassination.dsl` and `261_subtlety.dsl` have Outlaw's row (`aura_loss_pct(1) >= 60 and not defensive_held`) after
the Evasion rows.

## Periodic damage nobody removes

`_kits/defend_periodic.dsl` (`group_members < 10 and not has_aura($1) and aura_lowest_pct <= 25 and not
defensive_held`), ahead of the spec's `defend_deadly` row of the same spell. Arms, Feral and Restoration Shaman keep their
own rows.

| specs | spell | cooldown (DB2) |
|---|---|---|
| Fury 72 | Enraged Regeneration 184364 | 2 min charge |
| Elemental 262, Enhancement 263 | Astral Shift 108271 | 120 s |
| Balance 102, Restoration Druid 105 | Barkskin 22812 | 60 s |
| Holy Paladin 65 | Divine Protection 498 | 60 s |
| Arcane 62, Fire 63, Frost 64 | Ice Block 45438 (the mage does nothing for its duration) | charge |
| Devourer 1480 | Blur 198589 | charge |
| Devastation, Preservation, Augmentation | Obsidian Scales 363916 | charge |
| Discipline, Holy, Shadow | Desperate Prayer 19236 (more maximum health) | 90 s |
| Windwalker 269, Mistweaver 270 | Fortifying Brew 115203 | 6 min base |
| Frost and Unholy Death Knight | Icebound Fortitude 48792 | 120 s |
| the three Warlock specs | Unending Resolve 104773 | 180 s |

Left out: the Hunter specs (their kit spell is Exhilaration 109304, a heal: it would be spent at full health); the Rogue
specs (Evasion does nothing against periodic damage; Cloak of Shadows has its own row); specs whose files include neither
kit (Retribution 70, Havoc 577 and others); the tank specs.

`not has_aura($1)` does not see a buff under another id (Blur 212800, Fortifying Brew 120954); `ready()` covers it, as
in the two existing kits.

## Checks

`checks.sh` -> `checks.txt`; `offline-tests.txt` (`tests/run-offline-tests.sh` in the builder, 738342 assertions in 532
cases); `boot.txt`. `check-spells` gives the 13 `no-owner` findings the base has. `dslcheck.py` on one file does not expand
`include`, so each spec's compile is `compile_dsl.py`'s (54 rows) and the offline parse of the rows. `DBErrors.log` differs
from the slice's first boot only in creature guids and lower counts.

The slice's `configs/bots.d/bots.conf` lacked two keys the merged code reads; both are added there with their comment
blocks: `Bot.Dungeon.WalkOnLeftoverSeconds = 4`, `Bot.Dungeon.OverlapPullYards = 80`.
