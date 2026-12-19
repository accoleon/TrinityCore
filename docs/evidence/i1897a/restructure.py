"""Group BotDungeonMgr::Run's members into per-subsystem sub-structs (header rewrite + member-path rewrite)."""
import re, sys, glob, os
D = sys.argv[1]
H = D + '/BotDungeonMgr.h'
GROUPS = [  # (type, member, doc, fields/types)
 ('KillBookState', 'KillBook', 'The kill book and the loot pass (BotDungeonMgr.cpp).',
  'BookEntry Book BookCounted Lootable BookScanMs BookCreditTickMs LootScanMs'),
 ('PullState', 'Pull', 'The committed pack\'s clocks, the pull row\'s counts and the puller\'s holds (BotDungeonMgrPuller.cpp).',
  'PackClearedLogged PackClearedMs PackStartedMs PackIdleMs PackLastTickMs PackEngaged PackHealth PackWalkClear PackRanged '
  'AddsSeen PackLinked PackLinkedPuller EngagedSeen NoPackLogMs EngagedHoldSinceMs EngagedHoldGaveUp BossRoomHoldSinceMs '
  'BossRoomHoldGaveUp BossPullTrashOrder NextBossKnown NextBossHasPoint NextBossEntry NextBossX NextBossY NextBossRefreshMs'),
 ('PickState', 'Pick', 'The pack pick: refusals, the patrol gate, the ranged pull and the reach caches (BotDungeonMgrPackPicker.cpp).',
  'PullRefused PatrolFirstRefused PatrolWaitRoamer PatrolWaitSinceMs PatrolWaitEvalMs PatrolWaitTotalSinceMs PatrolWaitDone '
  'PatrolInPack RangedPullTarget RangedPullDone RangedPullPointTarget RangedPullX RangedPullY RangedPullZ RangedPullWalking '
  'RangedPullTryMs RangedPullRefusedLogged PullSkip BossRoomUnreachable PatrolReachEntry PatrolReachCache HeadReachEntry HeadReachCache'),
 ('ChainState', 'Chain', 'The chained pull (BotDungeonMgrPullChain.cpp).',
  'ChainId ChainGathering ChainStartMs ChainStopX ChainStopY ChainStopZ ChainTarget ChainTargetSinceMs ChainTrail ChainWait '
  'ChainFighting ChainWaitIdx ChainWaitMs ChainsDone ChainSkipped ChainOrder'),
 ('SpotState', 'Spot', 'The tank\'s hold spot and the sight pull (BotDungeonMgrTankSpot.cpp).',
  'HoldSpotSet HoldX HoldY HoldZ HoldOpenedMs HoldReturnLogged HoldComeTarget HoldComeSinceMs HoldComeBestYd HoldNotComingTarget '
  'HoldTarget HoldTargetSinceMs HoldTargetBestYd HoldReleasedTarget HoldBossKeptTarget HoldGateTarget SightTarget SightPhase '
  'SightX SightY SightZ SightStartMs SightPhaseMs SightSeenMs SightTestMs SightSpreadYd SightDone SightMemberSpot'),
 ('GateState', 'Gates', 'The movement gates and the dungeon gate (BotDungeonMgrMoveGate.cpp).',
  'PetRefusedBy MoveRefusedLogMs MoveRefusedBy OpenRefusedBy OpenHitSeen GateSpawn GateSpawns GateBuiltBoss GateUsed GateFails '
  'GateDoneLogged GateGaveUp GateCur GateBest GateBestMs GateStartMs GateSettleMs GateTryMs GateMoveMs GateUses GateLastWs '
  'GateHeldWalkMs GateHeld'),
 ('NavState', 'Nav', 'The tank\'s use link (BotDungeonMgrNavLink.cpp).', 'TankUseLinkId TankUseLinkMs'),
 ('GatherState', 'Gather', 'The party gather and hold, the human leash and the entry settle (BotDungeonMgrHold.cpp).',
  'RecoveringSinceMs Gathered CohesionLogMs WaitLogMs SightLogMs GatherClock WalkGather PullGather LinkGather LinkHoldGain '
  'LinkHoldBest RegroupGain RegroupProbe RegroupStranded LinkHoldExtended LeashHoldSinceMs LeashCallMs LeashCallToggle '
  'LeashAnnounced LeashGraceMs LeashGraceX LeashGraceY EntrySinceMs EntryLogMs EntrySeen'),
 ('PrepState', 'Prep', 'The first gather, the pre-pull and the healers\' ready hold (BotDungeonMgrPrep.cpp).',
  'EntryQuestWalks EntryQuestDone EntryQuestHoldSinceMs EntryQuestTimedOut FlaskCheckMs PrePullBoss PrePullStartMs PrePullEndMs '
  'PrePullLandMs PrePullDone PrePullWalkIn PrePullCentreX PrePullCentreY PrePullHoldX PrePullHoldY PrePullHoldZ PrePullSpots '
  'PrePullSettleBoss PrePullSettleMs ConjurePlacement ConjureWalk ConjurePlaced ConjureTaken ConjureWalks ConjureRetryMs '
  'ConjureHoldSinceMs ConjureTimedOut HealerHoldSinceMs HealerHoldSpentPull HealerHoldReopen'),
 ('WipeState', 'WipeWatch', 'The wipe cascade (BotDungeonMgrWipe.cpp).',
  'MembersOnMap DeadOnMap DeathTimes WipeSinceMs WipeRecoveries WipeLogMs WipeShape StrandClock WipeStrand'),
 ('ShelterState', 'Shelter', 'The shelter phase (BotDungeonMgrShelter.cpp).',
  'ShelterMember ShelterActive ShelterSeek ShelterSeekCycle ShelterSeekSinceMs ShelterLeadMs ShelterLeadEvalMs ShelterLastPhase '
  'ShelterMembers ShelterGateEvalMs ShelterGateHold ShelterGatePull ShelterGateTarget ShelterGateLogMs ShelterGateLogged'),
 ('EndState', 'End', 'The run\'s start and end rows and the ending phase\'s clocks (BotDungeonMgr.cpp).',
  'EndedBy BossDone BossTotal EndWritten TanklessSinceMs StartLogged EndingMs Departed EndingReason FinderFinishedMs FinderFinishedLogged'),
 ('WalkState', 'Walk', 'The guide walk\'s cursor, clocks and caches (BotDungeonMgrGuideWalk.cpp).',
  'DriveAnchorLogged GuidePathKeptLogged GuideResolved GuideOrder GuideSeedDone GuideTippedOrder GuideMoveLogOrder GuideMoveLogMs '
  'GuideInPlaceMs GuideKilled GuideClockOrder GuideStepMs GuideProgressMs GuideBestDistance GuideGauge GuideZEntry GuideZCache '
  'KillAnchor KillAnchorOrder KillAnchorSpawn KillAnchorZ GuidePathOrder GuidePathIdx GuidePathMs GuidePathTickMs GuideMoveTarget '
  'GuideOnlyFalse MemberTips'),
 ('RouteState', 'Route', 'The instance-route fallback (BotDungeonMgrGuideWalk.cpp).',
  'RouteOrder RouteKey RouteKeyIsRow RouteKeySet RouteProgressMs RouteFloorZ RouteFloorMs RouteBestDistance RouteGauge RouteTickMs '
  'RouteMoveLogMs RouteMoveKey RouteMoveKeySet RouteSkippedSpawns'),
]
where = {}
for t, m, doc, names in GROUPS:
    for n in names.split():
        assert n not in where, n
        where[n] = (t, m)
TYPES = {n for n in where if n[0].isupper() and n in
         'BookEntry PatrolReachEntry HeadReachEntry GateSpawn GatherClock LinkHoldGain RegroupProbe ConjurePlacement ConjureWalk StrandClock ShelterMember GuideZEntry'.split()}

lines = open(H).read().split('\n')
s = next(i for i, l in enumerate(lines) if l == '    struct Run')
e = next(i for i in range(s, len(lines)) if lines[i] == '    };')
body = lines[s + 2:e]
units, pend, i = [], [], 0
while i < len(body):
    l = body[i]; st = l.strip()
    if not st or st.startswith('//'):
        pend.append(l); i += 1; continue
    decl = [l]; depth = st.count('{') - st.count('}')
    while depth > 0 or not re.sub(r'//.*', '', decl[-1]).rstrip().endswith(';'):
        i += 1; decl.append(body[i]); t = re.sub(r'//.*', '', body[i]); depth += t.count('{') - t.count('}')
    i += 1
    code = re.sub(r'//.*', '', ' '.join(decl)).strip()
    m = re.match(r'struct (\w+)', code)
    name = m.group(1) if m else re.match(r'(?:mutable\s+)?.+?\s+(\w+)\s*(?:=.*|\{.*\})?;$', code).group(1)
    units.append((name, pend, decl)); pend = []
assert not [p for p in pend if p.strip()], pend
top, grp = [], {t: [] for t, *_ in GROUPS}
for name, lead, decl in units:
    (grp[where[name][0]] if name in where else top).append((lead, decl))
out = lines[:s + 2]
for lead, decl in top:
    out += lead + decl
for t, m, doc, _ in GROUPS:
    out += ['', f'        /// {doc}', f'        struct {t}', '        {']
    first = True
    for lead, decl in grp[t]:
        if first:
            while lead and not lead[0].strip():
                lead = lead[1:]
            first = False
        out += [('    ' + x if x.strip() else x) for x in lead + decl]
    out += ['        };', f'        {t} {m};']
out += lines[e:]
open(H, 'w').write('\n'.join(out))

# member paths: `.F` / `->F` -> `.M.F`, `Run::T` -> `Run::Type::T`
fields = [n for n in where if n not in TYPES]
fre = re.compile(r'(\.|->)(' + '|'.join(sorted(fields, key=len, reverse=True)) + r')\b(?!\s*\()')
tre = re.compile(r'\bRun::(' + '|'.join(TYPES) + r')\b')
for f in sorted(glob.glob(D + '/BotDungeonMgr*.cpp') + glob.glob(D + '/BotDungeonMgr*.h')):
    src = open(f).read()
    if f == H:   # only outside the Run struct body
        a = src.index('\n    struct Run\n'); b = src.index(f'        RouteState Route;\n', a)
        parts = [src[:a], src[a:b], src[b:]]
        parts[0] = fre.sub(lambda m: f'{m.group(1)}{where[m.group(2)][1]}.{m.group(2)}', parts[0])
        parts[2] = fre.sub(lambda m: f'{m.group(1)}{where[m.group(2)][1]}.{m.group(2)}', parts[2])
        new = ''.join(parts)
    else:
        new = fre.sub(lambda m: f'{m.group(1)}{where[m.group(2)][1]}.{m.group(2)}', src)
    new = tre.sub(lambda m: f'Run::{where[m.group(1)][0]}::{m.group(1)}', new)
    if new != src:
        open(f, 'w').write(new); print('rewrote', os.path.basename(f))
