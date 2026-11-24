#!/usr/bin/env python3
"""Final include list per part. An include stays when the compile needs it; an include the compile can do without stays
only when it is already inside the game PCH closure (no parse cost) and the part names what it declares."""
import sys, re
pch = set(open('pch-headers.txt').read().split())
ALIAS = {
    'DB2Stores.h': r'\bs\w+Store\b|DB2Manager|sDB2Manager', 'CellImpl.h': r'Cell::Visit|VisitGridObjects|VisitAllObjects|VisitWorldObjects',
    'GridNotifiers.h': r'Trinity::\w+(Searcher|Check|Checker|Worker|Accumulator|Deliverer)', 'GridNotifiersImpl.h': r'Trinity::\w+(Searcher|Worker)\b',
    'Containers.h': r'Trinity::Containers', 'DatabaseEnv.h': r'\b(World|Character|Login|Hotfix)Database\b', 'GameTime.h': r'GameTime::',
    'Timer.h': r'\bgetMSTime', 'Util.h': r'\b(urand|frand|irand|rand32|roll_chance_[if]|Tokenize|StrSplit|CalculatePct|AddPct|ApplyPct)\b',
    'StringConvert.h': r'StringTo<|Trinity::StringTo|Trinity::ToString', 'SharedDefines.h': r'\b(SPELL|QUEST|ITEM|UNIT|GAMEOBJECT|CREATURE|TEAM|RACE|CLASS)_[A-Z]',
    'QuestDef.h': r'\bQuest\b|QuestObjective', 'SpellAuras.h': r'\bAura\b|AuraApplication', 'SpellAuraEffects.h': r'\bAuraEffect\b',
    'SpellHistory.h': r'GetSpellHistory|SpellHistory', 'ConditionMgr.h': r'sConditionMgr|ConditionSourceType|CONDITION_SOURCE',
    'MovementDefines.h': r'MovementGeneratorType|\w+_MOTION_TYPE|MOTION_SLOT', 'Opcodes.h': r'\b(CMSG|SMSG)_',
    'ChatPackets.h': r'WorldPackets::Chat', 'NPCPackets.h': r'WorldPackets::NPC', 'PetPackets.h': r'WorldPackets::Pet',
    'QuestPackets.h': r'WorldPackets::Quest', 'GameObjectPackets.h': r'WorldPackets::GameObject', 'AreaTriggerPackets.h': r'WorldPackets::AreaTrigger',
    'GossipDef.h': r'GossipMenu|PlayerMenu|QuestMenu', 'Loot.h': r'\bLoot\b|LootItem', 'LootMgr.h': r'LootStore|LootTemplate|Loot\w*Store',
    'MoveSplineInit.h': r'MoveSplineInit', 'MoveSpline.h': r'movespline|MoveSpline', 'CharmInfo.h': r'CharmInfo|GetCharmInfo',
    'WaypointManager.h': r'sWaypointMgr|WaypointPath', 'SmartScriptMgr.h': r'sSmartScriptMgr|SmartScript|SMART_', 'Vehicle.h': r'\bVehicle\b|GetVehicleKit|VehicleSeat',
    'DynamicObject.h': r'DynamicObject', 'Transport.h': r'\bTransport\b|TransportBase|GetTransport', 'PathGenerator.h': r'PathGenerator|PATHFIND_',
    'DisableMgr.h': r'DisableMgr', 'ReputationMgr.h': r'GetReputationMgr|ReputationMgr', 'LFGMgr.h': r'sLFGMgr|lfg::', 'TerrainMgr.h': r'sTerrainMgr|TerrainInfo',
    'PhasingHandler.h': r'PhasingHandler', 'SceneMgr.h': r'GetSceneMgr|SceneMgr', 'AreaTrigger.h': r'\bAreaTrigger\b', 'AreaTriggerDataStore.h': r'sAreaTriggerDataStore',
    'algorithm': r'std::(sort|stable_sort|find|find_if|any_of|all_of|none_of|remove_if|min|max|unique|count|count_if|clamp|reverse|max_element|min_element|fill|copy|copy_if|transform|lower_bound|upper_bound|binary_search|partial_sort|nth_element)\b',
    'map': r'std::(multi)?map\b', 'unordered_map': r'std::unordered_map', 'unordered_set': r'std::unordered_set', 'set': r'std::set\b',
    'sstream': r'std::(o|i)?stringstream', 'string_view': r'std::string_view', 'limits': r'std::numeric_limits', 'mutex': r'std::(mutex|lock_guard|scoped_lock|unique_lock)',
    'cmath': r'std::(sqrt|abs|fabs|atan2|cos|sin|floor|ceil|pow|hypot|round|lround|fmod|isfinite|exp|log)\b|\b(sqrtf?|fabsf?|atan2f?|cosf?|sinf?|floorf?|ceilf?|powf?)\(',
    'chrono': r'std::chrono',
}
G = sys.argv[1]
for part in sys.argv[2:]:
    src = open(f'../../tree/src/server/game/Bots/{part}.cpp').read()
    lines = src.split('\n')
    removable = set(int(x) for x in open(f'final-{part}.txt').read().split())
    code = '\n'.join(l for l in lines if not l.startswith('#include'))
    keep, drop, seen = [], [], set()
    for i, l in enumerate(lines, 1):
        if not l.startswith('#include'): continue
        h = re.match(r'#include [<"]([^>"]+)[>"]', l).group(1)
        if h.endswith('Internal.h'): continue
        if h in seen: drop.append(h + '(dup)'); continue
        seen.add(h)
        if i not in removable: keep.append(l); continue
        if h in pch:
            pat = ALIAS.get(h, re.escape(h[:-2]) if h.endswith('.h') else None)
            if pat and re.search(pat, code): keep.append(l); continue
        drop.append(h)
    open(f'{G}/{part}.includes', 'w').write('\n'.join(keep) + '\n')
    print(part, 'keep', len(keep), 'drop', len(drop), ' '.join(drop))
