#!/usr/bin/env python3
"""The final fights of the Hard and Nightmare Prey targets as data -> one world migration and the table of targets.md.

    gen_prey_higher.py <combat.sql> <targets.md>

The Normal kits, the spell targets and the row builder are those of ../i1378c/gen_prey_targets.py; this file adds the
abilities seen on Hard or Nightmare and which kit each difficulty uses. Times are seconds.
"""
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'i1378c'))
import gen_prey_targets as normal
from gen_prey_targets import FACTION, RANDOM, SELF, SPELL, TARGETS, VICTIM, quote, rows

SPELL.update({
    1251531: ('Fireball Volley', SELF), 1253183: ('Super Shrink Ray', VICTIM), 1253227: ('Null-Magic Missiles', SELF),
    1253296: ('Mini Masher 9000', SELF), 1253761: ('Void Star', VICTIM), 1253863: ('Mind Rot Scream', SELF),
    1254265: ('Deathtouch Daggers', SELF), 1251887: ('Berserker Charge', VICTIM), 1251952: ('Fury Strike', VICTIM),
    1251953: ('Cyclone Axe', RANDOM), 1254933: ('Totemic Call', SELF), 1246520: ('Root Awakening', SELF),
    1255332: ('Gift of the Bloom', SELF), 1255623: ('Radiant Dawn', SELF), 1252758: ('Orbital Rupture', VICTIM),
    1256267: ('Unholy Rupture', SELF), 1271681: ('Wretched Hunger', SELF), 1257355: ('Bristle Barrage', VICTIM),
    1257216: ('Astral Impact', SELF),
})
GRAVITY_WELL, NULL_BEAM = 1255851, 1255822

# (spell, first min, first max, repeat min, repeat max)
MAGE_N = [(1251531, 1, 2, 17, 22), (1251372, 5, 6, 5, 8), (1251415, 8, 10, 8, 10), (1251420, 15, 17, 16, 20)]
TINKER_N = [(1253183, 1, 2, 23.5, 25), (1253227, 8.5, 9.5, 25, 26), (1253296, 17, 18, 25, 26)]
SHADOW_H = [(1253663, 1, 2, 16, 20), (1253761, 8, 9, 15, 16), (1253677, 12, 13, 16, 17)]
SHADOW_N = [(1253761, 1, 2, 14.5, 19), (1253863, 4.5, 5.5, 14.5, 19.5), (1253677, 8, 9, 14.5, 19)]
BLADE_N = [(1254265, 1, 2, 15.5, 16), (1254093, 6, 7, 15, 16)]
AXE_N = [(1251887, 1, 2, 18.5, 19.5), (1251952, 6, 7, 8, 14), (1251953, 10.5, 11.5, 13.5, 14)]
SHAMAN_N = [(1254777, 1, 2, 22, 24), (1254779, 5, 6, 16, 18), (1254933, 14, 15, 18, 19)]
THORN_H = [(1255324, 6, 7, 18, 23), (1246520, 12, 13, 40, 45), (1255332, 17, 18, 17, 20)]
PALADIN_N = [(1255452, 1, 2, 7, 9), (1255623, 5.5, 6.5, 14.5, 19.5), (1255466, 12.5, 13.5, 17, 18)]
VOIDBLADE_N = [(1252089, 1, 2, 11, 12.5), (1252408, 6, 7, 12, 12.5), (1252758, 10, 11, 12, 12.5)]
DEATH_H = [(1256204, 1, 2, 12, 14), (1256194, 7, 8, 12, 14), (1256267, 13.5, 14.5, 23, 24)]
WRETCHED_N = [(1271681, 1, 2, 35, 36), (1256691, 7.5, 8.5, 19, 20), (1256749, 9.5, 10.5, 13, 14), (1256640, 13.5, 14.5, 10, 13)]
DRUID_N = [(1256894, 1, 2, 5.5, 6.5), (1257355, 5.5, 6.5, 13.5, 19.5), (1257216, 8.5, 9.5, 13.5, 19.5)]


def void_nightmare(kit):
    return [(NULL_BEAM, 'after', GRAVITY_WELL) if a[1] == 'after' else a for a in kit]


# per pair of targets that share a kit: Hard kit or None for the Normal one, where it was read; the same for Nightmare
NORMAL = None
PAIRS = [
    (NORMAL, 'Emberlash KDZfqVnujxY: Pyroblast, Searing Fireball', MAGE_N, 'Sunbreaker hGzHGvPH0F0: Fireball Volley; the others from Normal'),
    (NORMAL, 'Ozwold rRWb4hY0L18: all', TINKER_N, 'L-N-0R 1X3JZE8pfcU: all'),
    (SHADOW_H, 'Deliah 9209eGcv4hU: all; Mordril yDjdm6KwU68: Mind Rot, Mass Mind Flay', SHADOW_N, 'Mordril j-j-LsXBacY, Deliah r7fopDBXjnE: all'),
    (NORMAL, 'Talasha GAfe41IodQA: all', BLADE_N, 'Hadim 9eCBxxHO5mU, N6szk-wn9F8: all'),
    (NORMAL, "Jo'zolo oVfpIIINlA8, Zadu 33xSeNr9uNQ: all", AXE_N, "Jo'zolo JRCkVEFIQx4, Zadu bHbV5aruUwc: all"),
    (NORMAL, 'Talon HP8wAtqCAeI, gCpEd9RGqbE, Wing N-vVHYQ7AA4: all', SHAMAN_N, 'Wing 0snHo8XXpns: all'),
    (NORMAL, 'Blazewing eqDq3c2nCyY, Swiftglade 8sd9HK62sAE: all', NORMAL, 'Blazewing 1hkhl3Ql980, 8lxLBZa5k8Q, Swiftglade Yj27K_6pdcs: all but Beckon Dragonhawk'),
    (THORN_H, 'Lamyne rOlZqn_Nbv8: all', THORN_H, 'Petyoll KKwH8SEK6i8: Blooming Bolt, Gift of the Bloom; Root Awakening from Hard'),
    (NORMAL, 'Vureem 5H6z2kxjHN4, Luxia RNMjSlWIOFM: all', PALADIN_N, 'Luxia qGhHpnZdqMs, Vureem bnh6Z2CYi7E: all'),
    (NORMAL, 'Nebulor xzhwVB6MNbo: all', void_nightmare, 'Nebulor L41ItOLfr4M: all (docs/reference/prey-consul-nebulor.md)'),
    (NORMAL, 'no Hard video: Normal', VOIDBLADE_N, 'Enigmalia lvgmZIY5mY4: all'),
    (DEATH_H, 'Vylenna 6qA3fNsXKJY: all; Bloodshatter PLN1dGAZNgQ: Fatal Grasp, Necrotic Coil', DEATH_H, 'no Nightmare video: Hard'),
    (NORMAL, 'Theldrin ae4mra6A0Y4, Neydra l1wJ-ZEDNqs: all', WRETCHED_N, 'Theldrin e0tv-XppXqU: all'),
    (NORMAL, 'no Hard video: Normal', DRUID_N, 'Edgath fmsCm0Cd2oQ: all'),
    (NORMAL, 'Dengzag M-Alxo0ArPI, Grothoz Lq3InNaZ9KQ: all', NORMAL, 'Dengzag HlLMGm1uvGo: all'),
]
# final creatures by target index: HealthModifier 8 on Hard and 10 to 13 on Nightmare, by name in creature_template
HARD = [246438, 246925, 246927, 246929, 246932, 246934, 246936, 246938, 246940, 246942, 246944, 246946, 246948, 246950, 246952,
        246954, 246956, 246958, 246960, 246963, 246965, 246968, 246972, 246974, 246976, 246978, 246980, 246982, 246985, 246987]
NIGHTMARE = [246439, 246926, 246928, 246930, 246933, 246935, 246937, 246939, 246941, 246943, 246945, 246947, 246949, 246951, 246953,
             246955, 246957, 246959, 246961, 246964, 246966, 246969, 246973, 246975, 246977, 246979, 246981, 246984, 246986, 246988]
CONTENT_TUNING = {2: 5223, 3: 5236}
LABEL = {2: 'Hard', 3: 'Nightmare'}


def kit_of(index, difficulty):
    kit = PAIRS[index // 2][0 if difficulty == 2 else 2]
    if kit is None:
        return TARGETS[index][2]
    return kit(TARGETS[index][2]) if callable(kit) else kit


# areatrigger: (id, radius, aura or None, script, creating spell, comment)
AREAS = [
    (39371, 3, None, 'at_prey_whirling_axe', 1251953, 'Cyclone Axe: 3 yd is an estimate, as for Whirling Axe'),
    (39504, 3, 1253237, '', 1253230, 'Null-Magic Missiles: the zone, the 3 yd of the impact'),
    (39549, 3, None, 'at_prey_void_star', 1253761, 'Void Star: the 3 yd of the effect'),
    (39751, 4, None, 'at_prey_radiant_dawn', 1255623, 'Radiant Dawn: 4 yd is an estimate, about the width of the arc in qGhHpnZdqMs'),
    (39835, 6, 1256323, '', 1256327, 'Unholy Rupture: the corrupted ground, the 6 yd of the strike'),
]


def sql():
    ids = ','.join(map(str, sorted(HARD + NIGHTMARE)))
    out = ['-- The final fights of the Hard and Nightmare Prey targets, generated by docs/evidence/i1378h/gen_prey_higher.py.',
           '-- Per target what was seen and what is taken over from Normal: docs/evidence/i1378h/targets.md.',
           f"UPDATE `creature_template` SET `faction`={FACTION}, `AIName`='SmartAI', `ScriptName`='npc_prey_target' WHERE `entry` IN ({ids});",
           '-- The content tuning of the Hard and of the Nightmare quests: level 90, health and damage by the item level of the hunter.']
    for d, entries in ((2, HARD), (3, NIGHTMARE)):
        out.append(f"UPDATE `creature_template_difficulty` SET `ContentTuningID`={CONTENT_TUNING[d]} WHERE `DifficultyID`=0 AND `Entry` IN ({','.join(map(str, entries))});")
    out.append(f"\nDELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN ({ids},252121);")
    lines = []
    for i, target in enumerate(TARGETS):
        for d, entries in ((2, HARD), (3, NIGHTMARE)):
            lines += rows(entries[i], f'{target[0]} ({LABEL[d]})', kit_of(i, d))
    lines.append("(252121,0,0,0,'',60,0,100,0,500,1000,5000,5000,0,'',11,1254937,0,0,0,0,0,0,NULL,1,0,0,0,0,NULL,0,0,0,0,'Incapacitator Totem - Every 5 Seconds - Cast ''Incapacitate''')")
    out.append("INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,"
               "`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,"
               "`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,"
               "`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,"
               "`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES\n" + ',\n'.join(lines) + ';')
    out.append("\n-- Incapacitator Totem and Rootbound Horror: summoned at the target's level\n"
               "UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=252121;\n"
               f"UPDATE `creature_template_difficulty` SET `ContentTuningID`={normal.CONTENT_TUNING} WHERE `DifficultyID`=0 AND `Entry` IN (248577,252121);")
    area = ','.join(str(a[0]) for a in AREAS)
    out += ['\n-- Ground effects of the abilities.',
            f"DELETE FROM `areatrigger_template_actions` WHERE `IsCustom`=0 AND `AreaTriggerId` IN ({area});",
            f"DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id` IN ({area});",
            f"DELETE FROM `areatrigger_template` WHERE `IsCustom`=0 AND `Id` IN ({area});"]
    for a in AREAS:
        out.append(f"-- {a[5]}")
        out.append(f"INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`VerifiedBuild`) VALUES ({a[0]},0,0,0);")
        out.append("INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`AnimId`,`SpellForVisuals`,`TimeToTargetScale`,`Shape`,`ShapeData0`,`ShapeData1`,`ScriptName`,`VerifiedBuild`) "
                   f"VALUES ({a[0]},0,{a[0]},0,0,-1,{a[4]},0,0,{a[1]},{a[1]},'{a[3]}',0);")
        if a[2]:
            out.append(f"INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`,`IsCustom`,`ActionType`,`ActionParam`,`TargetType`) VALUES ({a[0]},0,1,{a[2]},2);")
    names = [(1253228, 'spell_prey_null_magic_missiles'), (1253301, 'spell_prey_mini_masher_crush'), (1253761, 'spell_prey_void_star'), (1254933, 'spell_prey_totemic_call_earthgrab'),
             (1254933, 'spell_prey_totemic_call_incapacitator'), (1256267, 'spell_prey_unholy_rupture'), (1257216, 'spell_prey_astral_impact')]
    out.append("\nDELETE FROM `spell_script_names` WHERE `ScriptName` IN (" + ','.join(f"'{n}'" for _, n in names) + ");")
    out.append("INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES\n" + ',\n'.join(f"({s},'{n}')" for s, n in names) + ';')
    return '\n'.join(out) + '\n'


def table():
    def text(kit):
        return '<br>'.join(f'{SPELL[a[0]][0]} {a[0]}: ' + (f'straight after {SPELL[a[2]][0]}' if a[1] == 'after' else
                                                         f'first {a[1]:g}-{a[2]:g}, every {a[3]:g}-{a[4]:g}') for a in kit)
    out = ['| target | difficulty | creature | final fight (seconds) | read in |', '|---|---|---|---|---|']
    for i, target in enumerate(TARGETS):
        pair = PAIRS[i // 2]
        for d, entries, kit, source in ((2, HARD, pair[0], pair[1]), (3, NIGHTMARE, pair[2], pair[3])):
            out.append(f'| {target[0]} | {LABEL[d]} | {entries[i]} | ' + ('the Normal kit' if kit is None else text(kit_of(i, d))) + f' | {source} |')
    return '\n'.join(out)


if __name__ == '__main__':
    pathlib.Path(sys.argv[1]).write_text(sql())
    doc = pathlib.Path(sys.argv[2])
    head = doc.read_text().split('<!-- table -->')[0] if doc.exists() else ''
    doc.write_text(head + '<!-- table -->\n' + table() + '\n')
