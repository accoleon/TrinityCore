#!/usr/bin/env python3
"""The combat of the 30 Normal Prey targets as data -> two world migrations.

    gen_prey_targets.py <targets.sql> <nebulor.sql>

Timers are seconds after the pull (first cast) and between casts (repeat), read from the videos named in targets.md.
"""
import pathlib
import sys

VICTIM, SELF, RANDOM = 2, 1, 5  # SmartAI target types

# spell id: (name, target)
SPELL = {
    1251372: ('Searing Fireball', VICTIM), 1251415: ('Pyroblast', VICTIM), 1251420: ('Flamestrike', RANDOM),
    1252829: ('Gut-Wrenching Shock', VICTIM), 1252868: ('Multi-Shrink Ray', VICTIM), 1253007: ('Missile Barrage', SELF),
    1253663: ('Mind Rot', SELF), 1253677: ('Mass Mind Flay', VICTIM),
    1254093: ('Void Laceration', VICTIM), 1254163: ('Umbral Daggers', SELF),
    1251714: ('Raging Strike', VICTIM), 1251801: ('Whirling Axe', RANDOM),
    1254777: ('Lava Burst', VICTIM), 1254779: ('Chain Lightning', VICTIM), 1254818: ('Earthgrab Totem', SELF),
    1249775: ('Shoot', VICTIM), 1254956: ('Flaming Trickshot', VICTIM), 1255170: ('Explosive Scattershot', SELF),
    1255202: ('Beckon Dragonhawk', SELF),
    1255324: ('Blooming Bolt', VICTIM), 1246154: ('Wildroot Weave', SELF),
    1255452: ('Zealous Hammer', VICTIM), 1255567: ('Crusader Storm', SELF), 1255466: ('Impending Justice', SELF),
    1255701: ('Void Curse', SELF), 1255851: ('Gravity Well', SELF), 1255885: ('Umbral Beam', VICTIM), 1255822: ('Null Beam', VICTIM),
    1252089: ('Void Slash', VICTIM), 1252408: ('Call of the Void', SELF), 1252522: ('Orbital Burst', VICTIM),
    1256204: ('Fatal Grasp', SELF), 1256194: ('Necrotic Coil', SELF),
    1256749: ('Murderous Lunge', VICTIM), 1256640: ('Vampiric Puncture', VICTIM), 1256691: ('Arcane Devour', SELF),
    1256894: ('Celestial Wrath', SELF), 1256934: ('Bristle Burst', VICTIM),
    1257542: ('Corrupted Flames', SELF), 1257548: ('Umbral Flare', SELF), 1257802: ('Shadowflame Burst', VICTIM),
}

# (spell, first min, first max, repeat min, repeat max); a tuple (spell, 'after', other) follows the other cast at once
MAGE = [(1251372, 1, 2, 5, 8), (1251415, 7, 9, 8, 10), (1251420, 15, 17, 16, 20)]
MAGE_A = [(1251415, 1, 2, 12, 15), (1251372, 7, 8, 5, 7)]
TINKER = [(1252829, 1, 2, 6, 9), (1252868, 13, 14, 12, 14), (1253007, 21, 22, 20, 24)]
TINKER_A = [(1252868, 1, 2, 12, 14), (1252829, 6, 7, 7, 9)]
SHADOW = [(1253663, 1, 2, 16, 20), (1253677, 8, 9, 16, 17)]
SHADOW_A = [(1253663, 1, 2, 16, 20), (1253677, 7, 8, 16, 17)]
BLADE = [(1254093, 1, 2, 11, 15), (1254163, 6, 8, 14, 15)]
AXE_RAGE = [(1251714, 1, 3, 7, 10)]
AXE = AXE_RAGE + [(1251801, 5, 7, 13, 14)]
SHAMAN = [(1254777, 1, 2, 9, 14), (1254779, 5, 6, 16, 18), (1254818, 10, 12, 15, 18)]
SHAMAN_A = [(1254818, 1, 2, 15, 18), (1254777, 4, 5, 8, 10)]
HUNTER = [(1249775, 0, 1, 3, 5), (1254956, 7, 8, 11, 14), (1255170, 11, 12, 12, 14), (1255202, 16, 17, 40, 45)]
HUNTER_A = [(1249775, 0, 1, 3, 5), (1255170, 11, 12, 12, 14)]
THORN = [(1255324, 1, 2, 8, 9), (1246154, 5, 7, 40, 45)]
PALADIN = [(1255452, 1, 2, 7, 8), (1255567, 11, 12, 9, 15), (1255466, 19, 20, 18, 23)]
PALADIN_A = [(1255466, 1, 2, 17, 18), (1255452, 5, 7, 7, 8)]
SINGULARIS = [(1255701, 1, 2, 7, 9), (1255851, 3, 4, 13, 16), (1255885, 'after', 1255851)]
VOID_A = [(1255885, 1, 2, 13, 16), (1255701, 5, 6, 5, 8)]
NEBULOR = [(1255701, 1, 2, 4, 9), (1255851, 11, 12, 13, 16), (1255885, 'after', 1255851)]
VOIDBLADE = [(1252089, 1, 2, 13, 14), (1252408, 5, 6, 12, 13), (1252522, 9, 10, 12, 13)]
VOIDBLADE_A = [(1252089, 1, 2, 13, 14)]
DEATH = [(1256204, 1, 2, 13, 14), (1256194, 7, 8, 12, 14)]
WRETCHED = [(1256749, 1, 2, 12, 16), (1256640, 5, 6, 10, 13), (1256691, 11, 16, 17, 20)]
WRETCHED_A = [(1256749, 1, 2, 11, 12), (1256640, 5, 6, 10, 13)]
DRUID = [(1256894, 1, 2, 6, 7), (1256934, 13, 14, 15, 16)]
DRUID_A = [(1256934, 1, 2, 15, 16), (1256894, 6, 7, 6, 7)]
SHADOWFLAME = [(1257542, 1, 2, 5, 7), (1257548, 17, 19, 24, 26), (1257802, 24, 26, 24, 26)]
SHADOWFLAME_A = [(1257802, 1, 2, 24, 26), (1257542, 5, 6, 5, 7)]

# quest order: name, final target of the Normal hunt, its abilities, the ambusher's
TARGETS = [
    ('Magister Sunbreaker', 246434, MAGE, MAGE_A), ('Magistrix Emberlash', 246491, MAGE, MAGE_A),
    ('Senior Tinker Ozwold', 246492, TINKER, TINKER_A), ('L-N-0R the Recycler', 246493, TINKER, TINKER_A),
    ('Mordril Shadowfell', 246494, SHADOW, SHADOW_A), ('Deliah Gloomsong', 246495, SHADOW, SHADOW_A),
    ('Phaseblade Talasha', 246496, BLADE, BLADE), ('Nexus-Edge Hadim', 246498, BLADE, BLADE),
    ("Jo'zolo the Breaker", 246499, AXE, AXE_RAGE), ('Zadu, Fist of Nalorakk', 246500, AXE, AXE_RAGE),
    ("The Talon of Jan'alai", 246501, SHAMAN, SHAMAN_A), ("The Wing of Akil'zon", 246502, SHAMAN, SHAMAN_A),
    ('Ranger Swiftglade', 246503, HUNTER, HUNTER_A), ('Lieutenant Blazewing', 246504, HUNTER, HUNTER_A),
    ('Petyoll the Razorleaf', 246505, THORN, THORN), ('Lamyne of the Undercroft', 246506, THORN, THORN),
    ('High Vindicator Vureem', 246507, PALADIN, PALADIN_A), ('Crusader Luxia Maxwell', 246508, PALADIN, PALADIN_A),
    ('Praetor Singularis', 246509, SINGULARIS, VOID_A), ('Consul Nebulor', 246510, NEBULOR, VOID_A),
    ('Executor Kaenius', 246511, VOIDBLADE, VOIDBLADE_A), ('Imperator Enigmalia', 246512, VOIDBLADE, VOIDBLADE_A),
    ('Knight-Errant Bloodshatter', 246514, DEATH, DEATH), ('Vylenna the Defector', 246515, DEATH, DEATH),
    ('Lost Theldrin', 246516, WRETCHED, WRETCHED_A), ('Neydra the Starving', 246517, WRETCHED, WRETCHED_A),
    ('Thornspeaker Edgath', 246518, DRUID, DRUID_A), ('Thorn-Witch Liset', 246519, DRUID, DRUID_A),
    ('Grothoz, the Burning Shadow', 246520, SHADOWFLAME, SHADOWFLAME_A),
    ('Dengzag, the Darkened Blaze', 246521, SHADOWFLAME, SHADOWFLAME_A),
]
FIRST_AMBUSHER = 247334
AMBUSH_TEXT = [302303, 302304, 302305, 302306, 302308, 302309, 302310, 302311, 302312, 302313, 302314, 302315, 302316, 302317,
               302318, 302319, 302320, 302321, 302322, 302323, 302324, 302325, 302327, 302328, 302329, 302330, 302332, 302333,
               302334, 302335]
RETREAT_TEXT = list(range(302351, 302381))
TEXT = {int(k): v for k, v in (line.split('\t', 1) for line in
                               pathlib.Path(__file__).with_name('broadcast.tsv').read_text().splitlines())}
CONTENT_TUNING = 5224
FACTION = 16
NEBULOR_INDEX = 19


def quote(text):
    return text.replace("'", "''")


def rows(entry, name, kit):
    out, ident = [], 0

    def add(event, params, action, target, comment, chance=100, flags=0):
        nonlocal ident
        out.append(f"({entry},0,{ident},0,'',{event},0,{chance},{flags},{','.join(map(str, params))},'',"
                   f"{action[0]},{','.join(map(str, action[1:] + (0,) * (8 - len(action))))},NULL,{target},0,0,0,0,NULL,0,0,0,0,"
                   f"'{quote(name + ' - ' + comment)}')")
        ident += 1

    timed = 0
    for ability in kit:
        spell = ability[0]
        what, target = SPELL[spell]
        if ability[1] == 'after':
            timed += 1
            add(83, (ability[2], 0, 0, 0, 0), (67, timed, 1, 1, 0, 0, 100), SELF,
                f"On {SPELL[ability[2]][0]} Cast - Queue {what}")
            # Cast flag 1 interrupts a filler that came due in the same update
            add(59, (timed, 0, 0, 0, 0), (11, spell, 1), target, f"After {SPELL[ability[2]][0]} - Cast '{what}'")
        else:
            add(0, tuple(int(1000 * v) for v in ability[1:5]) + (0,), (11, spell), target, f"In Combat - Cast '{what}'")
    return out


def emit(path, chosen, head):
    entries = [e for i in chosen for e in (TARGETS[i][1], FIRST_AMBUSHER + i)]
    ids = ','.join(map(str, sorted(entries)))
    sql = [head]
    sql.append(f"UPDATE `creature_template` SET `faction`={FACTION}, `AIName`='SmartAI', `ScriptName`='npc_prey_target' WHERE `entry` IN ({ids});")
    sql.append(f"UPDATE `creature_template_difficulty` SET `ContentTuningID`={CONTENT_TUNING} WHERE `DifficultyID`=0 AND `Entry` IN ({ids});")
    sql.append(f"\nDELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN ({ids});")
    lines = [r for i in chosen for r in rows(TARGETS[i][1], TARGETS[i][0], TARGETS[i][2]) + rows(FIRST_AMBUSHER + i, TARGETS[i][0], TARGETS[i][3])]
    sql.append("INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`Difficulties`,`event_type`,`event_phase_mask`,"
               "`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,"
               "`event_param_string`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,"
               "`action_param6`,`action_param7`,`action_param_string`,`target_type`,`target_param1`,`target_param2`,`target_param3`,"
               "`target_param4`,`target_param_string`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES\n" + ',\n'.join(lines) + ';')
    ambushers = ','.join(str(FIRST_AMBUSHER + i) for i in chosen)
    sql.append(f"\n-- Group 0 is the ambush line, group 1 the retreat line; the hunt says them.\nDELETE FROM `creature_text` WHERE `CreatureID` IN ({ambushers});")
    lines = []
    for i in chosen:
        for group, (text, what) in enumerate(((AMBUSH_TEXT[i], 'ambush'), (RETREAT_TEXT[i], 'retreat'))):
            lines.append(f"({FIRST_AMBUSHER + i},{group},0,'{quote(TEXT[text])}',12,0,100,0,0,0,0,{text},0,'{quote(TARGETS[i][0])} - {what}')")
    sql.append("INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,"
               "`SoundPlayType`,`BroadcastTextId`,`TextRange`,`comment`) VALUES\n" + ',\n'.join(lines) + ';')
    open(path, 'w').write('\n'.join(sql) + '\n')


# areatrigger: (id, radius, aura or None, script, creating spell, comment)
AREAS = [
    (39319, 6, 1251426, '', 1251428, 'Flamestrike: burning ground, the 6 yd of the impact'),
    (39364, 3, None, 'at_prey_whirling_axe', 1251801, 'Whirling Axe: 3 yd is an estimate, the client data gives no size'),
    (39411, 40, 1252412, '', 1252408, "Call of the Void: the 40 yd of the damage aura's own radius"),
    (41922, 6, 1255854, '', 1255855, "Gravity Well: the client draws the circle with a 6 yd radius, whatever radius the server sends"),
]


def shared():
    ids = ','.join(str(a[0]) for a in AREAS)
    out = ["\n-- Ground effects of the abilities (spell effect 179 looks them up by its misc value).",
           f"DELETE FROM `areatrigger_template_actions` WHERE `IsCustom`=0 AND `AreaTriggerId` IN ({ids});",
           f"DELETE FROM `areatrigger_create_properties` WHERE `IsCustom`=0 AND `Id` IN ({ids});",
           f"DELETE FROM `areatrigger_template` WHERE `IsCustom`=0 AND `Id` IN ({ids});"]
    for a in AREAS:
        out.append(f"-- {a[5]}")
        out.append(f"INSERT INTO `areatrigger_template` (`Id`,`IsCustom`,`Flags`,`VerifiedBuild`) VALUES ({a[0]},0,0,0);")
        out.append("INSERT INTO `areatrigger_create_properties` (`Id`,`IsCustom`,`AreaTriggerId`,`IsAreatriggerCustom`,`Flags`,`AnimId`,`SpellForVisuals`,`TimeToTargetScale`,`Shape`,`ShapeData0`,`ShapeData1`,`ScriptName`,`VerifiedBuild`) "
                   f"VALUES ({a[0]},0,{a[0]},0,0,-1,{a[4]},0,0,{a[1]},{a[1]},'{a[3]}',0);")
        if a[2]:
            out.append(f"INSERT INTO `areatrigger_template_actions` (`AreaTriggerId`,`IsCustom`,`ActionType`,`ActionParam`,`TargetType`) VALUES ({a[0]},0,1,{a[2]},2);")
    out.append("""
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_prey_earthgrab_totem','spell_prey_explosive_scattershot','spell_prey_impending_justice','spell_prey_missile_barrage','spell_prey_gravity_well','spell_prey_fatal_grasp');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1254818,'spell_prey_earthgrab_totem'),
(1255170,'spell_prey_explosive_scattershot'),
(1255466,'spell_prey_impending_justice'),
(1253008,'spell_prey_missile_barrage'),
(1255851,'spell_prey_gravity_well'),
(1256204,'spell_prey_fatal_grasp');

-- Murderous Lunge: the leap (speed is an estimate) lands as 1256757
DELETE FROM `jump_charge_params` WHERE `id`=1574;
INSERT INTO `jump_charge_params` (`id`,`speed`,`treatSpeedAsMoveTimeSeconds`,`unlimitedSpeed`,`minHeight`,`maxHeight`,`triggerSpellId`) VALUES (1574,0.6,1,0,NULL,NULL,1256757);
""")
    out.append(f"-- Earthgrab Totem, Farstrider Dragonhawk, Lasher: summoned at the target's level; the totem pulses Earthgrab\n"
               f"UPDATE `creature_template_difficulty` SET `ContentTuningID`={CONTENT_TUNING} WHERE `DifficultyID`=0 AND `Entry` IN (248493,252051,252171);\n"
               "DELETE FROM `creature_template_addon` WHERE `entry`=252051;\n"
               "INSERT INTO `creature_template_addon` (`entry`,`auras`) VALUES (252051,'1254833');")
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    others = [i for i in range(30) if i != NEBULOR_INDEX]
    head = ("-- The Normal Prey targets' combat: {what}, generated by docs/evidence/i1378c/gen_prey_targets.py.\n"
            "-- Per target two entries: the final target of the Normal hunt and its ambusher. Timers and their sources: docs/evidence/i1378c/targets.md.")
    emit(sys.argv[1], others, head.format(what='every target but Consul Nebulor'))
    with open(sys.argv[1], 'a') as f:
        f.write(shared())
    emit(sys.argv[2], [NEBULOR_INDEX], head.format(what='Consul Nebulor'))
