import re, sys
D = sys.argv[1]
P = D + '/BotDungeonMgrPuller.cpp'
L = open(P).read().split('\n')
def seg(a, b):            # 1-based inclusive line range
    return L[a - 1:b]
def ded(lines):
    return [l[4:] if l.startswith('    ') else l for l in lines]
assert L[42] == 'bool BotDungeonMgr::UpdatePuller(Player* bot, Run& run, uint32 now, bool movementOverridden)'
assert L[159] == '    if (!run.Pack.empty())' and L[421] == '    }' and L[1078] == '}'
assert L[144].startswith('    float const pullRangeYards') and L[145].startswith('    uint32 const pullRange =')
assert L[476].startswith('    // No pack: pick the next one.') and L[613] == '    if (!target && run.Guided)' and L[850] == '    }'
assert L[493].startswith('    auto const EmitPullHeld') and L[511] == '    };' and L[515].startswith('    auto const BossRoomHolds') and L[540] == '    };'
assert L[542].startswith('    float const walkClearRange')
assert L[894].startswith('    // The run\'s *party hold*, in one place')
out = L[:42]
out += ['bool BotDungeonMgr::UpdatePuller(Player* bot, Run& run, uint32 now, bool movementOverridden)', '{',
        '    if (!PullerPrelude(bot, run, now))', '        return false;', '',
        '    if (!run.Pack.empty())', '        return PullerFightPack(bot, run, now, movementOverridden);', '',
        '    if (PullerPrePickHolds(bot, run, now, movementOverridden))', '        return false;', '',
        '    PullPick pick;',
        '    if (std::optional<bool> const result = PullerPick(bot, run, now, movementOverridden, pick))',
        '        return *result;', '',
        '    return PullerCommit(bot, run, now, movementOverridden, pick);', '}', '']
# prelude: 45-143, 148-158
out += ['bool BotDungeonMgr::PullerPrelude(Player* bot, Run& run, uint32 now)', '{']
out += seg(45, 144) + seg(148, 158) + ['', '    return true;', '}', '']
# fight: inner of 160-422
out += ['bool BotDungeonMgr::PullerFightPack(Player* bot, Run& run, uint32 now, bool movementOverridden)', '{']
out += ded(seg(162, 421)) + ['}', '']
# pre-pick holds 424-475: a stop is `return true`
holds = [l.replace('return false;', 'return true;') for l in seg(424, 475)]
out += ['bool BotDungeonMgr::PullerPrePickHolds(Player* bot, Run& run, uint32 now, bool movementOverridden)', '{']
out += holds + ['', '    return false;', '}', '']
# EmitPullHeld / BossRoomHolds as members
emit = seg(492, 512); boss = seg(514, 541)
emit_body = ded(emit[3:-1])     # lines inside the lambda braces
boss_body = ded(boss[4:-1])
out += ['/// The run\'s throttled "held" row, shared by the proximity finder\'s hold and', '/// the guided walk\'s density hold.',
        'void BotDungeonMgr::EmitPullHeld(Player* bot, Run& run, uint32 now, PullDensity const& density, char const* why,',
        '    char const* heldBy, float range)', '{'] + emit_body + ['}', '']
out += ['/// A boss pull waits while its room holds a pack the density gate refuses, for at most',
        '/// `Bot.Dungeon.PullTimeoutSeconds`; after that the boss is pulled with the room as it stands.',
        'bool BotDungeonMgr::BossRoomHolds(Player* bot, Run& run, uint32 now, bool movementOverridden, PullDensity const& density)', '{'] + boss_body + ['}', '']
def calls(lines):
    lines = [re.sub(r'\bEmitPullHeld\(', 'EmitPullHeld(bot, run, now, density, ', l) for l in lines]
    return [re.sub(r'\bBossRoomHolds\(\)', 'BossRoomHolds(bot, run, now, movementOverridden, density)', l) for l in lines]
out = out[:-len(emit_body) - len(boss_body) - 14] + calls(out[-len(emit_body) - len(boss_body) - 14:])
aliases = ['    std::vector<ObjectGuid>& pack = pick.Pack;', '    Creature*& target = pick.Target;',
           '    char const*& picker = pick.Picker;']
# pick: 477-606 (no lambdas, no walkClearRange), guided call, 853-893
pick_head = seg(477, 491)
assert pick_head[1].startswith('    std::vector<ObjectGuid> pack;') and pick_head[2].startswith('    Creature* target = nullptr;')
assert pick_head[5].startswith('    char const* picker = "";') and pick_head[13].startswith('    PullDensity const density =')
ph = [pick_head[0]] + aliases[:2] + pick_head[3:5] + [aliases[2]] + pick_head[6:13] + \
     ['    pick.Density = MeasurePullDensity(bot, run);', '    PullDensity const& density = pick.Density;'] + pick_head[14:]
out += ['std::optional<bool> BotDungeonMgr::PullerPick(Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick)', '{',
        '    float const pullRangeYards = std::max(0.0f, sBotConfig->Dungeon.PullRange);',
        '    uint32 const pullRange = uint32(pullRangeYards);', '']
out += calls(ph + seg(544, 613))
out += ['    if (!target && run.Guided)',
        '        if (std::optional<bool> const result = PullerGuideWalk(bot, run, now, movementOverridden, pick))',
        '            return result;', '']
out += calls(seg(853, 893)) + ['', '    return std::nullopt;', '}', '']
# guide walk: inner of 614-851
gw = ded(seg(616, 850))
out += ['std::optional<bool> BotDungeonMgr::PullerGuideWalk(Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick)', '{',
        '    Creature*& target = pick.Target;', '    std::vector<ObjectGuid>& pack = pick.Pack;', '    char const*& picker = pick.Picker;',
        '    PullDensity const& density = pick.Density;', '    float const walkClearRange = std::max(0.0f, sBotConfig->Dungeon.WalkClearRange);', '']
out += calls(gw) + ['', '    return std::nullopt;', '}', '']
# commit 895-1078
out += ['bool BotDungeonMgr::PullerCommit(Player* bot, Run& run, uint32 now, bool movementOverridden, PullPick& pick)', '{',
        '    std::vector<ObjectGuid>& pack = pick.Pack;', '    Creature* const target = pick.Target;', '    char const* const picker = pick.Picker;',
        '    PullDensity const& density = pick.Density;', '']
out += seg(895, 1079)
out += L[1079:]
open(P, 'w').write('\n'.join(out))
