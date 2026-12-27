#!/usr/bin/env python3
"""split.py DIR BINARY : exclusive split of the time below Map::Update into the parts of a dungeon map (each sample counts once), then the parts of Unit/Creature updates."""
import collections, runpy, sys, io, contextlib
d, b = sys.argv[1:3]; extra = sys.argv[3:]
sys.argv = ['a', d, b] + extra
with contextlib.redirect_stdout(io.StringIO()): g = runpy.run_path(__file__.replace('split.py', 'analyze.py'))
sel, N = g['sel'], g['N']
def has(st, *p): return any(any(x in s for x in p) for s in st)
part, sub = collections.Counter(), collections.Counter()
def who(st):
    for s in st:
        if s.startswith('Player::Update('): return 'player'
        if s.startswith('Creature::Update(') : return 'creature'
    return ''
CREATURE = [('UpdateMovementCapabilities', 'movement capabilities'), ('ThreatManager::Update(', 'threat list'), ('Unit::_UpdateSpells', 'auras and spell history'), ('Unit::UpdateSplineMovement', 'spline position'),
    ('MotionMaster::Update', 'movement generators and paths'), ('WorldObject::Update(', 'events and heartbeat'), ('AIUpdateTick', 'AI'), ('DoMeleeAttackIfReady', 'swings'), ('ModifyAuraState', 'health aura states')]
for st, c in sel.items():
    if has(st, 'BotAI::UpdateAI', 'BotMgr::'): p = 'bot code (BotAI::UpdateAI)'
    elif has(st, 'Player::Update('): p = 'players without bot code'
    elif has(st, 'Creature::Update('): p = 'creatures'
    elif has(st, 'GameObject::Update('): p = 'game objects'
    elif has(st, 'AreaTrigger::Update('): p = 'area triggers'
    elif has(st, 'DynamicObject::Update('): p = 'dynamic objects'
    elif has(st, 'ProcessRelocationNotifies'): p = 'relocation notifies'
    elif has(st, 'SendObjectUpdates'): p = 'object updates'
    elif has(st, 'ObjectUpdater::Visit') or has(st, 'VisitNearbyCellsOf', 'VisitInReach', 'TakeUpdateTime'): p = 'walk over the cells'
    elif has(st, 'WorldSession::Update'): p = 'sessions'
    elif has(st, 'PrepareSimulationReach'): p = 'reach of the players'
    else: p = 'rest of Map::Update: ' + (st[1][:50] if len(st) > 1 else 'self')
    part[p] += c
    if p in ('players without bot code', 'creatures'):
        q = next((n for k, n in CREATURE if has(st, k)), 'own time and rest'); sub[(p, q)] += c
alloc = sum(c for st, c in sel.items() if has(st[-3:], 'malloc', 'operator new', 'operator delete', '[libc') )
print(f'{N} samples, {N*0.002:.0f} s')
for p, c in part.most_common(22): print(f'{100*c/N:6.2f} %  {p}')
for (p, q), c in sorted(sub.items(), key=lambda x: (x[0][0], -x[1])): print(f'{100*c/N:6.2f} %  {p}: {q}')
leaf = collections.Counter()
for st, c in sel.items(): leaf['libc' if 'libc.so' in st[-1] else 'libstdc++' if 'libstdc' in st[-1] else 'vdso (clock reads)' if 'vdso' in st[-1] else 'server'] += c
print({k: f'{100*v/N:.2f}' for k, v in leaf.items()})
