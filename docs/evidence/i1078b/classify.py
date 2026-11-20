#!/usr/bin/env python3
"""Item 1078: classify the creatures that joined a pull beyond its committed pack.

Usage: classify.py <bots-events.sqlite> <run_id[,run_id]> <map> <spawns.tsv> [--group G]

spawns.tsv is the world DB's creature rows of the map (spawns.sql): guid, id, name, x, y, z, MovementType,
wander_distance, formation leader guid, creature_addon PathId, faction, map.

A pull window runs from a Group.pull.pull result=pulling row to the group's next result=pulling row (else its last
Group row). Every Group.pull.kill row with in_pack=false inside it is put in one cause:
  f  summoned (spawn_id 0): a boss script's adds or another script summon
  d  a patrol: the spawn has a waypoint path (MovementType 2 or creature_addon PathId)
  b  linked: the spawn is one assistance hop from the pull's cluster, by the core's rule (Creature::CallAssistance /
     AnyAssistCreatureInRangeCheck; AssistDelayEvent sets SetNoCallAssistance on every assistant, so one hop): the
     cluster is the head spawn plus the spawns within Bot.Dungeon.PackRadius (12 yd 3D) of it; a spawn of the same
     faction id within CreatureFamilyAssistanceRadius (10 yd 3D) of a cluster member, or a creature_formations
     member of one, is linked. Line of sight is not checked offline (an upper bound on b) - the real group is
     bigger than the pack PickNextPack / CollectPackAround committed
  a1 another group, killed while the committed pack was still alive (before the pull's `cleared` row): the party's
     approach or advance reached a second group mid-pull
  a2 another group, killed after the committed pack was dead (after `cleared`): the fight outlived the pack, or the
     walk / the next pick reached it before the next pull opened
A pull also carries flags: e = a `Group.lead.regroup result=gave_up` row of the group between the previous pull's
start and this one (the gather timeout opened it); u = the pull ended with `result=gave_up` (the puller never reached
the pack: PullTimeoutSeconds).
"""
import json
import math
import sqlite3
import sys
from collections import Counter, defaultdict

ASSIST = 10.0
PACK = 12.0


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    only = None
    if '--group' in sys.argv:
        only = sys.argv[sys.argv.index('--group') + 1]
        args.remove(only)
    db, runs, mapid, spawns_path = args[0], [int(r) for r in args[1].split(',')], int(args[2]), args[3]

    spawns = {}
    for line in open(spawns_path):
        f = line.rstrip('\n').split('\t')
        if len(f) < 12 or not f[0].isdigit() or int(f[11]) != mapid:
            continue
        spawns[int(f[0])] = dict(entry=int(f[1]), name=f[2], x=float(f[3]), y=float(f[4]), z=float(f[5]),
                                 move=int(f[6]), leader=int(f[8]), path=int(f[9]), faction=int(f[10]))

    con = sqlite3.connect(f'file:{db}?mode=ro', uri=True)
    q = ','.join('?' * len(runs))
    rows = con.execute(
        f"SELECT run_id, t, type, payload FROM event WHERE run_id IN ({q}) AND subsystem='Group' AND map = ? "
        f"AND ((feature='pull' AND type IN ('pull','kill')) OR (feature='lead' AND type='regroup')) ORDER BY t, id",
        runs + [mapid]).fetchall()

    hostile = {json.loads(p).get('entry') for _, _, ty, p in rows if ty in ('kill', 'pull')}
    hostile.discard(None)
    pool = {g: s for g, s in spawns.items() if s['entry'] in hostile}

    def pos(s):
        return (s['x'], s['y'], s['z'])

    def closure(head):
        h = pool[head]
        cluster = {g for g, o in pool.items() if g == head or math.dist(pos(h), pos(o)) <= PACK}
        linked = set(cluster)
        for c in cluster:
            s = pool[c]
            for g, o in pool.items():
                if g in linked:
                    continue
                same_formation = bool(s['leader']) and s['leader'] == o['leader']
                assists = o['faction'] == s['faction'] and math.dist(pos(s), pos(o)) <= ASSIST
                if assists or same_formation:
                    linked.add(g)
        return linked

    by_group = defaultdict(list)
    for run_id, t, ty, p in rows:
        d = json.loads(p)
        g = d.get('group')
        if not g or (only and g != only):
            continue
        by_group[(run_id, g)].append((t, ty, d))

    totals = Counter()
    pull_causes = Counter()
    pulls_over = 0
    npulls = 0
    print('group | pull_n | picker | head | pack | kills | extras by cause | flags')
    for (run_id, g), evs in sorted(by_group.items()):
        pulls = [(i, t, d) for i, (t, ty, d) in enumerate(evs) if ty == 'pull' and d.get('result') == 'pulling']
        for k, (i, t0, d0) in enumerate(pulls):
            t1 = pulls[k + 1][1] if k + 1 < len(pulls) else evs[-1][0] + 1
            prev_t = pulls[k - 1][1] if k else 0
            win = [(t, ty, d) for t, ty, d in evs if t0 <= t < t1]
            cleared = next((t for t, ty, d in win if ty == 'pull' and d.get('result') == 'cleared'
                            and d.get('pull_n') == d0.get('pull_n')), None)
            gave_up = any(ty == 'pull' and d.get('result') == 'gave_up' and d.get('pull_n') == d0.get('pull_n')
                          for t, ty, d in win)
            gather_gave_up = any(ty == 'regroup' and d.get('result') == 'gave_up'
                                 for t, ty, d in evs if prev_t <= t < t0 + 1)
            kills = [(t, d) for t, ty, d in win if ty == 'kill']
            head = None
            cands = [s for s in pool.items() if s[1]['entry'] == d0.get('entry')]
            if cands:
                head = min(cands, key=lambda s: math.dist((s[1]['x'], s[1]['y']), (d0['target_x'], d0['target_y'])))[0]
            linked = closure(head) if head else set()
            causes = Counter()
            for t, d in kills:
                if d.get('in_pack'):
                    continue
                sid = d.get('spawn_id') or 0
                s = spawns.get(sid)
                if not sid:
                    c = 'f'
                elif s and (s['move'] == 2 or s['path']):
                    c = 'd'
                elif sid in linked:
                    c = 'b'
                elif cleared is None or t < cleared:
                    c = 'a1'
                else:
                    c = 'a2'
                causes[c] += 1
            flags = ('e' if gather_gave_up else '') + ('u' if gave_up else '')
            npulls += 1
            if len(kills) > d0.get('pack', 0):
                pulls_over += 1
            totals.update(causes)
            if causes:
                pull_causes[max(causes, key=causes.get)] += 1
            for fl in flags:
                pull_causes['flag_' + fl] += 1
            print(f"{g[-2:]} | {d0.get('pull_n')} | {d0.get('picker')} | {d0.get('name')} | {d0.get('pack')} | "
                  f"{len(kills)} | {dict(causes) or '-'} | {flags or '-'} | linked_group={len(linked)}")
    print(f'pulls {npulls}, pulls with more kills than pack {pulls_over}')
    print('extra kills by cause:', dict(totals))
    print('pulls by main cause / flag:', dict(pull_causes))


if __name__ == '__main__':
    main()
