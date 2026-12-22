#!/usr/bin/env python3
"""causes.py PARTY.json LEVEL: for the seconds of the trash fights in which fewer creatures than the log's mean of a combat second live, what
the puller did or which rule kept it: creature-seconds short of that mean per cause. A second belongs to `death` when a member died earlier in the same stretch
of fighting. Also the overlap share of the waves (first hits less than 8 s apart are one wave; it overlaps when a creature of an earlier one still lives)."""
import sys, json, collections as C
REF = 5.0   # creatures of an average combat second of the logged run
# the creatures of the instance: a party that has left it goes on fighting elsewhere in the same archive
DEN = {241808, 241809, 241813, 241814, 241816, 241869, 241872, 241874, 241876, 241911, 245139, 245143, 245145, 245146, 245148, 245190, 245567, 245752, 245855, 241812, 246404, 244100, 244759, 244889}


def trash_of(p):
    """the trash of the instance: not first hit in a boss's encounter"""
    return [v for v in p['life'] if int(v[0].split('-')[-2]) in DEN and not any(a - 1 <= v[1] <= b for a, b, n in p['enc'])]


def waves(life):
    out = []
    for k, s, l in sorted(((v[0], v[1], v[2]) for v in life), key=lambda v: v[1]):
        if out and s - out[-1]['last'] < 8: out[-1]['m'].append((s, l)); out[-1]['last'] = s
        else: out.append(dict(t=s, last=s, m=[(s, l)]))
    return out


def overlap(w):
    n = 0
    for i, x in enumerate(w[1:], 1):
        x['alive'] = sum(1 for y in w[:i] for s, l in y['m'] if s <= x['t'] <= l)
        n += x['alive'] > 0
    return n


def stretches(life):
    out = []
    for a, b in sorted((v[1], v[2]) for v in life):
        if out and a <= out[-1][1] + 4: out[-1][1] = max(out[-1][1], b)
        else: out.append([a, b])
    return out


def key(why):
    if not why: return why
    if ':' in why:
        first = why.split(',')[0].split(':')[1]
        return 'next pull: ' + first
    b = why.split(',')
    order = ['nobody_fights', 'boss', 'dead', 'raid_buff', 'tank_health', 'member_health', 'off_tank', 'fought_short']
    if len(b) > 1 and set(b) <= {'tank_health', 'member_health', 'off_tank', 'fought_short'}: return 'several: ' + '+'.join(b)
    return next((x for x in order if x in b), why)


def states(rows, end):
    """(t, state) changes."""
    st = [(0, 'no refusal row')]
    for t, ty, p in rows:
        r = p.get('result')
        if ty == 'leftover':
            if r == 'refused': st.append((t, 'no pack open' if p['why'] == 'not_asked' else key(p['why'])))
            elif r in ('overlap', 'walk_on'): st.append((t, 'walks: ' + r))
            elif r == 'no_pull': st.append((t, 'after no_pull (10 s)'))
            elif r == 'joined': st.append((t, 'joined'))
            else: st.append((t, 'after ' + r))
        elif ty == 'chain':
            if r in ('begin', 'brings_one'): st.append((t, 'gather draws'))
            elif r in ('gathered', 'stand'): st.append((t, 'gather stands'))
        elif ty == 'pull' and r == 'pulling': st.append((t, 'pull opened'))
        elif ty == 'pull' and r in ('cleared', 'gave_up'): st.append((t, 'no pack open'))
    return st


def main():
    ps = [p for p in json.load(open(sys.argv[1])) if p['level'] == int(sys.argv[2])]
    lost = C.Counter(); secs = C.Counter(); dlost = C.Counter(); tot = alive = 0; wn = wo = 0; dw = 0
    for p in ps:
        trash = trash_of(p)
        w = waves(trash); wo += overlap(w); wn += len(w) - 1
        st = states(p['rows'], p['end']); i = 0
        for a, b in stretches(trash):
            dead = min([t for t, g in p['dead'] if a <= t <= b], default=1e9)
            t = a
            while t < b:
                while i + 1 < len(st) and st[i + 1][0] <= t: i += 1
                n = sum(v[1] <= t <= v[2] for v in trash); tot += 1; alive += n; d = max(0.0, REF - n)
                if t >= dead: dlost[st[i][1]] += d; dw += 1
                else: lost[st[i][1]] += d; secs[st[i][1]] += 1
                t += 1
    print(f'level {sys.argv[2]}: {len(ps)} parties, {tot} combat seconds, {alive / tot:.2f} creatures per second, waves overlapping {wo}/{wn} = {wo / wn:.2f}; seconds after a death {dw}')
    a, b = sum(lost.values()), sum(dlost.values())
    print(f'creature-seconds short of {REF}: {a + b:.0f}, after a member\'s death {b:.0f}, before {a:.0f}')
    for k, v in lost.most_common(28): print(f'{v:7.0f} {v / a:5.1%} {secs[k]:6d} s  {k}')


if __name__ == '__main__': main()
