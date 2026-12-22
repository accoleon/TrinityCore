"""Every second a +24 party is out of combat from the key start to The Hoardmonger's pull, by cause, from a bots-events
database.

usage: split.py DB RUN [--gaps]

The window ends at The Hoardmonger's engage, at `Group.gate.failed`, or at the party's last damage row, whichever is first.
A second is `fight` when a member dealt or took damage in it or in the second before. Causes, first match wins:
  wipe            Group.wipe detected -> Group.recovery resume
  key start       before the first Group.pull.pull pulling
  dead            Group.recovery start -> the last `alive_again` before its resume (a corpse waits for its resurrection)
  top-up          after that -> Group.recovery resume (health, healer mana, party buffs)
  walk to pack    after a pull row `pulling`, the tank moving
  patrol in way   the same, the tank standing after a Group.pull.approach `blocked` row
  pull stands     the same, the tank standing otherwise
  loot window     Group.pull.pull `cleared` -> + 4 s (Bot.Dungeon.LootSeconds)
  healer hold     Group.pull.healer_hold held -> ready
  incense         a Group.boon.use `used` row later in the same gap, or in the 4 s before
  offering walk   a Group.gate.use `used` row later in the same gap, or a chosen offering after the route, the tank moving
  offering click  the same, the tank standing
  regroup         Group.lead.regroup holding -> gathered
  no decision     none of these
"""
import collections, json, math, sqlite3, statistics, sys

KINDS = ['wipe', 'key start', 'walk to pack', 'patrol in way', 'pull stands', 'loot window', 'dead', 'top-up', 'healer hold',
         'incense', 'offering walk', 'offering click', 'regroup', 'no decision']
LOOT_S = 4


def parties(c, run):
    out = {}
    for name, t in c.execute("select b.name, e.t from event e join bot b using(guid) where e.run_id=? and feature='run' and "
                             "type='keystone' and json_extract(payload,'$.result')='running' and json_extract(payload,'$.level')=24", (run,)):
        s = name[-2:]
        out[s] = min(t, out.get(s, t))
    return out


def load(c, run, sfx, t0):
    mem = dict(c.execute("select guid, name from bot where name like ?", ('%' + sfx,)))
    q = ','.join(map(str, mem))
    tank = next(g for g, n in mem.items() if n.startswith('Viadok'))
    rows = [(round((t - t0) / 1000, 3), g, f, ty, x, y, json.loads(p)) for t, g, f, ty, x, y, p in c.execute(
        f"select t, guid, feature, type, x, y, payload from event where run_id=? and guid in ({q}) and t>=? and subsystem='Group' "
        "and type not in ('stop','follow','order','defensive_hit','stand_pack','unstick','route_skip') order by t, id", (run, t0))]
    dmg = [(t - t0) / 1000 for (t,) in c.execute(
        f"select t from event where run_id=? and guid in ({q}) and subsystem='Combat' and feature='damage' and type in "
        "('done','white','taken') and t>=? order by t", (run, t0))]
    pos = [((t - t0) / 1000, x, y) for t, x, y in c.execute(
        "select t, x, y from event where run_id=? and guid=? and x is not null and t>=? order by t", (run, tank, t0))]
    return mem, tank, rows, dmg, pos


def classify(c, run, sfx, t0):
    mem, tank, rows, dmg, pos = load(c, run, sfx, t0)
    if not dmg:
        return None
    end, why = dmg[-1], 'log end'
    for t, g, f, ty, x, y, p in rows:
        if f == 'gate' and ty == 'failed' and t < end: end, why = t, 'gate failed'
        if f == 'pull' and ty == 'engaged' and p.get('entry') == 241812 and t < end: end, why = t, 'boss'
    n = int(end)
    fight = [False] * (n + 2)
    for t in dmg:
        for b in (int(t), int(t) + 1):
            if b < len(fight): fight[b] = True
    at = [None] * (n + 2)
    for t, x, y in pos:
        if t < n + 1: at[int(t)] = (x, y)
    for b in range(1, n + 2):
        if at[b] is None: at[b] = at[b - 1]
    def moving(b):
        a, z = at[max(0, b - 1)], at[min(n, b + 2)]
        return bool(a and z and math.dist(a, z) >= 3.0)
    ev = collections.defaultdict(list)
    for t, g, f, ty, x, y, p in rows:
        ev[f, ty, p.get('result') or p.get('state') or ''].append((t, g, p))
    def spans(a, z):
        out = []; o = None
        for t, k in sorted([(t, 0) for t, _, _ in a] + [(t, 1) for t, _, _ in z]):
            if k == 0 and o is None: o = t
            elif k == 1 and o is not None: out.append((o, t)); o = None
        if o is not None: out.append((o, 1e9))
        return out
    wipes = spans(ev['wipe', 'wipe', 'detected'], ev['recovery', 'resume', ''])
    recov = spans(ev['recovery', 'start', ''], ev['recovery', 'resume', ''])
    alive = [t for t, _, _ in ev['run', 'sync', 'alive_again']]
    heal = spans(ev['pull', 'healer_hold', 'held'], ev['pull', 'healer_hold', 'ready'] + ev['pull', 'healer_hold', 'gave_up'])
    group = spans(ev['lead', 'regroup', 'holding'], ev['lead', 'regroup', 'gathered'] + ev['lead', 'regroup', 'gave_up'])
    pulls = [t for t, _, _ in ev['pull', 'pull', 'pulling']]
    cleared = [t for t, _, _ in ev['pull', 'pull', 'cleared']]
    blocked = [t for t, _, _ in ev['pull', 'approach', 'blocked']]
    boon = [t for t, _, _ in ev['boon', 'use', 'used']]
    gate = [t for t, _, _ in ev['gate', 'use', 'used']]
    route = [t for t, _, p in ev['pull', 'route_pull', '']]
    first = pulls[0] if pulls else 1e9
    ins = lambda b, S: any(a <= b + 1 and b < z for a, z in S)
    cls = [None] * n; gaps = []
    b = 0
    while b < n:
        if fight[b]: cls[b] = 'fight'; b += 1; continue
        e = b
        while e < n and not fight[e]: e += 1
        g0 = b
        for s in range(b, e):
            pull = max([t for t in pulls if g0 - 3 <= t <= s + 1], default=None)
            later = lambda T: any(s <= t <= e + 1 for t in T)
            rec = next(((a, z) for a, z in recov if a <= s + 1 and s < z), None)
            if ins(s, wipes): k = 'wipe'
            elif s < first: k = 'key start'
            elif rec:
                back = max([t for t in alive if rec[0] <= t <= rec[1]], default=rec[1])
                k = 'dead' if s < back else 'top-up'
            elif pull is not None:
                k = 'walk to pack' if moving(s) else 'patrol in way' if any(pull - 1 <= t <= s + 1 for t in blocked) else 'pull stands'
            elif any(t <= s + 1 and s < t + LOOT_S for t in cleared): k = 'loot window'
            elif ins(s, heal): k = 'healer hold'
            elif later(boon) or any(s - 4 <= t <= s for t in boon): k = 'incense'
            elif later(gate) or (any(t <= s for t in gate) and route and s > gate[0]): k = 'offering walk' if moving(s) else 'offering click'
            elif ins(s, group): k = 'regroup'
            else: k = 'no decision'
            cls[s] = k
        gaps.append((b, e, collections.Counter(cls[b:e])))
        b = e
    walked = 0.0
    for s in range(n):
        if cls[s] == 'walk to pack' and at[s] and at[s + 1]: walked += math.dist(at[s], at[s + 1])
    return {'n': n, 'why': why, 'cls': cls, 'gaps': gaps, 'pulls': len([t for t in pulls if t < n]), 'walked': walked,
            'deaths': len([1 for a, z in recov if a < n]), 'rows': rows, 'tank': tank}


if __name__ == '__main__':
    db, run = sys.argv[1], int(sys.argv[2])
    c = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
    P = parties(c, run); tot = collections.defaultdict(list)
    print('| party | ends | span s | in combat | ' + ' | '.join(KINDS) + ' | pulls | yd walked |')
    print('|---' * (len(KINDS) + 6) + '|')
    for sfx in sorted(P):
        r = classify(c, run, sfx, P[sfx])
        if not r: continue
        k = collections.Counter(r['cls'])
        for x in KINDS + ['fight']: tot[x].append(k[x])
        tot['n'].append(r['n']); tot['p'].append(r['pulls']); tot['w'].append(r['walked'])
        print(f"| {sfx} | {r['why']} | {r['n']} | {k['fight'] / r['n']:.2f} | " + ' | '.join(str(k[x]) for x in KINDS) + f" | {r['pulls']} | {r['walked']:.0f} |")
        if '--gaps' in sys.argv:
            for b, e, cn in r['gaps']:
                if e - b >= 6: print(f"    {b}-{e} {dict(cn)}")
    print(f"| mean | | {statistics.mean(tot['n']):.0f} | {sum(tot['fight']) / sum(tot['n']):.2f} | " + ' | '.join(f'{statistics.mean(tot[x]):.0f}' for x in KINDS)
          + f" | {statistics.mean(tot['p']):.0f} | {statistics.mean(tot['w']):.0f} |")
