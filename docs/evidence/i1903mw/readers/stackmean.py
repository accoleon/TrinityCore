#!/usr/bin/env python3
"""stackmean.py SPELL [RUNS]: the logged stack count of a buff each second, on bosses and on trash. A removebuff and applybuff of the same
millisecond carry no stack count: those seconds keep the count before them. With a separate duration per application the mean times 60 over
the duration is the gains a minute."""
import sys, statistics as S, collections as C
import abil
mpc = abil.mpc
spell = int(sys.argv[1])
for rid, r, end in abil.refs(sys.argv[2].split(',') if len(sys.argv) > 2 else abil.RUNS[:7]):
    pl = r.players(); act = r.master()[0]; boss, trash, ev = set(), C.defaultdict(set), C.defaultdict(list)
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] == 'damage' and e.get('sourceID') in pl and e.get('targetID') not in pl:
            t = int(r.fs(e['timestamp'])); trash[e['sourceID']].add(t)
            if act.get(e['targetID'], {}).get('subType') == 'Boss': boss.add(t)
    # a boss second: the boss was struck, and its fight has run for 20 s
    warm = {t for t in boss if sum(x in boss for x in range(t - 20, t)) >= 12}
    for e in r.events('Buffs', 'Friendlies', 0, end, check=False):
        if e.get('abilityGameID') == spell and e.get('targetID') in pl: ev[e['targetID']].append(e)
    for o, es in ev.items():
        n, tl, ups = 0, {}, C.Counter()
        for e in es:
            t = int(r.fs(e['timestamp']))
            if e['type'] in ('applybuffstack', 'removebuffstack'):
                if e['type'] == 'applybuffstack': ups[e['stack'] - n] += 1
                n = e['stack']
            elif e['type'] == 'applybuff' and not n: n = 1
            tl[t] = n
        cur, b, w = 0, [], []
        for t in range(int(end)):
            cur = tl.get(t, cur)
            if t in trash[o]: (b if t in warm else w if t not in boss else []).append(cur)
        print(rid, f"{pl[o]['spec']:20s} boss {S.mean(b or [0]):5.2f} stacks in {len(b)} s ({S.mean(b or [0]) * 4:.0f}/min)   trash {S.mean(w or [0]):5.2f} in {len(w)} s   rises {dict(ups.most_common(6))}")
