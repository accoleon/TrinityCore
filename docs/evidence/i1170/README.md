# Item 1170: Holy Paladin Tower of Radiance 231642

- Change: `spell_pal_tower_of_radiance` (spell_paladin.cpp) casts 88852 (energize 1 Holy Power) on the paladin on every Flash of Light 19750 / Holy Light 82326 cast (spell_proc 231642, cast phase, masks 0x40000000 / 0x400); world migration `2026_11_23_06_world_i1170_tower_of_radiance.sql`; native 65 rotation migration `2026_11_23_04_characters_bot_rotation_i1170.sql` (new last row: Flash of Light on the tank while topped off and Holy Power < 5).
- `counts.txt`: per pull, per healer, DEBUGTEMP1170 casts (non-triggered FoL/HL) vs 88852 energizes (analyze.py). `busy.txt`: busy.py (item 1073) per healer-pull. Raw windows: RAW-WINDOWS.md.
- Staging: item 1169's scripts (slice renamed), 3 parties x (Protection Warrior, Holy Paladin, Frost Mage), level 90, Maisara Caverns Normal, 3 Frenzied Berserker 248684, tank hurt 3%/s for 40 s. p-1 warm-up, p-2..p-4, then p-5 as a replacement for p-2 Qholyb (that bot walked off in Stormwind and never entered the instance pull: busy.txt `no windows`).
- The DEBUGTEMP1170 energize line reads Holy Power before the effect applies (effect hook); the rise is visible in the next cast line's `holy_power`.
