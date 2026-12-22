"""table.py SETS: one line a gather with what it began with."""
import sys
from lib import *
if __name__ == '__main__':
    A = G(*sys.argv[1].split(',')); print({CD[k][1]: round(v) for k, v in CDS.items()})
    last = None
    for g in A:
        f = g['f']; k = (g['set'], f['run'], g['s'])
        if k != last: print(f"== {k} +{g['lv']} deaths {[(round(t), m) for t, m, *_ in f['deaths']][:12]} wipes {[round(t) for t, _ in f['wipes']]}"); last = k
        if g['lv'] and g['i'] > 9: continue
        t = g['stand']; H = ' '.join(f"{m[0]}{hp(f, m, g['t0']):.0f}" for m in ('Brew','Resto','Feral','Arms','Outlaw')); r = [CD[s][1] for s in CD if CD[s][2] in ('lust','group','burst') and left(f, s, t) > 0]
        mana = Series(f['mana']).at(g['t0']); e = collections.Counter(NAME.get(x[2], x[2]) for x in g['met'].values())
        print(f"  {g['i']} td {g['td']:.0f} t0 {g['t0']:.0f} st {t:.0f} te {g['te']:.0f} pulls {g['pulls']} n {g['n']}+{g['beside']} met {len(g['met'])} old {len(g['old'])} ch {g['chance'] if g['chance'] is None else round(g['chance'],2)} {g['d']['reason']} {g['o'].get('outcome')} | {H} mana {mana and mana[1] and round(mana[1])} | down {','.join(r)} | {dict(e)} | {'BOSS '+g['boss'] if g['boss'] else ''} deaths {[(round(a - g['stand']), m, NAME.get(k, k)) for a, m, k in g['deaths']]}{' WIPE' if g['wipe'] else ''}")
