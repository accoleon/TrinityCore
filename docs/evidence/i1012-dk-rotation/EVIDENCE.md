# Item 1012 - Death Knight cost gate, rotations, and the lost Abyssal Zealot fights

Slice `slice-i1012`; staged human Death Knight bots (CharacterLoadout 1288 gear, item level 29) at
Stormsong Valley (10-70) Alliance step_order 446 (quest 51278). Counts: `events.sh` over the slice's
event log (`events.txt`; raw file in `RAW-WINDOWS.md`). Runs: 2 = gate binary with the old rotation
rows, 3 = new rotations, 4 = + `power_before`/`runes_before` on cast events, 5 = + the Frost AoE
Frost Strike fallback.

## Acceptance

- `fight_end` result=won entry=137215 at level 30: event 6788 (run 3, Zealfrost, 2 kills, 13.0 s,
  hp 100 -> 44.5). Unholy (Zealunholy) also won two 137215 fights (11744, 12225).
- SPELL_FAILED_NO_POWER from the rotation: 4 in run 2 (old rows, Obliterate 49020 at 1 rune, Frost
  Strike 49143 at 30 Runic Power), 0 in runs 3-5 for all five Death Knight bots.
- Blood (Zealblood): Marrowrend 47, Blood Boil 39, Death Strike 28, Death and Decay 21, Heart Strike
  18; 10 fights won, 0 lost. Unholy: Festering Strike 37, Outbreak 24, Death Coil 22, Epidemic 13.

## Why the level-30 Frost Death Knight loses

1. Pull size. The step's area holds 17 spawns of its five npc_ids within 60 yd of the step point and 6
   Abyssal Zealots within 30 yd of one spawn; `CreatureFamilyAssistanceRadius` 10 brings neighbours in.
   At the retreat line the projection is losing at 2-6 attackers (`events.txt`, retreat starts).
2. Numbers, fresh gear: the bot deals about 460-640 damage per second to its target (Zealot 6051 ->
   1434 hp in 10 s; Abyssal Prophet 9013 hp in 12-14 s). One Zealot (7886 hp at level 30, Shadow Blade
   274061 every 20-30 s) takes about 240 per second off the bot (7776 hp): one Zealot is about 17 s to
   kill against about 32 s to die, two are about 34 s against 16 s. The bot wins against one, loses
   against two or more.
3. The retreat: 30 of 38 retreats ended `died`. The melee bot runs at the Zealots' speed, takes their
   hits and stops dealing damage (cast gaps of 5-11 s, OUT_OF_RANGE and LINE_OF_SIGHT refusals).
4. The death loop: the bot is revived in place 4 s after death, inside the camp, and is attacked again
   at once (run 3, fights at 20:10:11, :23, :35 PST, started_by=attacked).
5. Broken gear: after about 20 deaths every equipped item of Zealfrost read durability 0 (14 slots);
   from 20:17 PST Obliterate, Frostscythe and Frost Strike were refused SPELL_FAILED_EQUIPPED_ITEM_CLASS,
   and single-attacker fights were lost (time to kill 50-88 s). `Bot.AutoRepair.Enabled = 0`; repair
   only on a vendor detour within `Bot.Vendor.DetourRange` 60 yd.

Rune regeneration is normal: about 0.3-0.38 runes per second between casts (3 runes recharging,
10 s base), more with Empower Rune Weapon's rune ticks. Runes read 0-3 at most casts: the bot is
rune-limited as a Frost Death Knight is.

## Not in the rotation

- Unholy: the core's `spell_dk_raise_dead` (46584 EFFECT_0 is TRIGGER_SPELL 1242866 in this DB2) and
  `spell_dk_festering_strike` (Festering Wound 194310 is gone, EFFECT_1 is ENERGIZE) do not run (boot
  errors). No permanent ghoul and no Lesser Ghoul 1254252 stacks: Dark Transformation, Putrefy and
  Scourge Strike rules never match.
