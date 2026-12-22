#!/usr/bin/env python3
"""table.py LOG.json OURS.json [LEVEL]: the offensive cooldowns of the group, the +24 logs beside the stored parties. Fight seconds: a creature stands between its
first and last hit. idle: combat seconds a cooldown stood ready before its use (its shortest logged gap taken as the cooldown)."""
import sys, json, statistics as st, collections as C
K = {('DeathKnight', 49028): 'Dancing Rune Weapon', ('DeathKnight', 46585): 'Raise Dead', ('Paladin', 31884): 'Avenging Wrath', ('Paladin', 432459): 'Holy Armaments', ('Rogue', 121471): 'Shadow Blades',
     ('Rogue', 185313): 'Shadow Dance', ('Rogue', 280719): 'Secret Technique', ('Rogue', 426591): "Goremaw's Bite", ('Warrior', 107574): 'Avatar', ('Warrior', 167105): 'Colossus Smash', ('Warrior', 227847): 'Bladestorm', ('Shaman', 114050): 'Ascendance',
     ('Shaman', 191634): 'Stormkeeper', ('Shaman', 443454): 'Ancestral Swiftness', ('Shaman', 'lust'): 'Bloodlust'}
MERGE = {446035: 227847, 432472: 432459, 32182: 'lust', 2825: 'lust'}
CDS = {49028: 90, 46585: 120, 31884: 90, 432459: 45, 121471: 90, 185313: 30, 280719: 30, 426591: 45, 107574: 60, 167105: 30, 227847: 30, 114050: 120, 191634: 30, 443454: 30, 'lust': 600, 'potion': 300, 'trinket': 90}
def key(u, side):
    a = MERGE.get(u['spell'], u['spell']); c = u['cls'].replace(' ', '')
    if c == 'DeathKnight' or True:
        n = u['name']
        if n in ('Liquid Luster', "Light's Potential", 'Potion of Recklessness') or (n.startswith('consumable') and any(x in n for x in ('Luster', 'Potential', 'Recklessness'))): return (c, 'potion')
        if n in ("Voracious Heart of Ula'tek", 'Soulcoiler Ritual Vessel') or n.startswith('trinket'): return (c, 'trinket')
    return (c, a)
def table(runs):
    tot = C.defaultdict(list); fight = 0
    for r in runs:
        iv = sorted(r['fights']); fight += sum(b - a for a, b in iv); by = C.defaultdict(list)
        for u in r['uses']: by[key(u, 0)].append(u)
        for k, v in by.items():
            v.sort(key=lambda u: u['t']); q = []
            for u in v:
                if q and u['t'] - q[-1]['t'] < 3: continue
                q.append(u)
            p = None
            for u in q:
                ready = 0 if p is None else p['t'] + CDS.get(k[1], 60)
                u['idle'] = sum(max(0, min(b, u['t']) - max(a, ready)) for a, b in iv); tot[k].append(u); p = u
    return tot, fight
def main():
    L = json.load(open(sys.argv[1])); O = json.load(open(sys.argv[2])); lv = int(sys.argv[3]) if len(sys.argv) > 3 else 24
    main, f1 = table(L[:1]); rest, f2 = table(L[1:]); ours, f3 = table([r for r in O if r['level'] == lv and r['run'][:2] in ('ks', 'ky')])
    m = lambda v: f'{st.median(v):.0f}' if v else '-'
    print(f'combat s: log {f1:.0f}, other logs {f2:.0f}, ours {f3:.0f}. a cell: uses per 10 min of combat | median creatures | median s after the wave | median s left | idle s | share with under 10 s left')
    for k in list(K) + [(c, x) for c in ('DeathKnight', 'Paladin', 'Rogue', 'Warrior', 'Shaman') for x in ('potion', 'trinket')]:
        row = []
        for t, f in ((main, f1), (rest, f2), (ours, f3)):
            v = t.get(k, [])
            n = sum(1 for r in L[1:] if any(s.startswith(k[0]) for s in r['specs'])) / max(1, len(L) - 1) if t is rest else 1
            row.append(f"{600 * len(v) / f / max(n, .14):4.1f} | {m([u['alive'] for u in v])} | {m([u['at'] for u in v])} | {m([u['left'] for u in v])} | {m([u['idle'] for u in v])} | {sum(u['left'] < 10 for u in v) / len(v):.2f}" if v else '-')
        print(f"{k[0]} {K.get(k, k[1])}", *row, sep=' || ')


if __name__ == "__main__":
    main()
