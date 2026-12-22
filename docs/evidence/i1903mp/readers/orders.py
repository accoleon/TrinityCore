#!/usr/bin/env python3
"""orders.py DB:RUN[,RUN] ... : the target orders of Den of Nalorakk per archive, creature, role and specialization: given, accepted, struck
(`landed`), refused by reason, closed without a hit by how long they were held, and the ones given again to the same member on the same creature
after a close without a hit or a refusal (`again`; `in 3 s`: within that of the close). --spec splits by specialization. Orders are paired by run, party and id."""
import sys, sqlite3, json, collections as C, os
from multiprocessing import Pool
def load(arg):
    path, runs = arg.split(':'); db = sqlite3.connect(f'file:{path}?immutable=1', uri=True)
    spec = {g: s for g, s in db.execute('select guid,max(spec) from encounter_player where spec>0 group by 1')}
    out = {}
    for run, t, g, pl in db.execute(f"select run_id,t,guid,payload from event where run_id in ({runs}) and map=2825 and subsystem='Group' and feature='controller' and type='order' order by id"):
        p = json.loads(pl)
        if p.get('kind') != 'target': continue
        k = (run, p['party'], g, p['order_id'], p['target_guid'])
        o = out.setdefault(k, dict(run=run, party=p['party'], bot=g, guid=p['target_guid'], entry=p['target_entry'], name=p['target'], role=p['role'],
            spec=spec.get(g, 0), t0=t, acc=None, end=None, state=None, reason='', dmg=0, first=-1, share=p['share']))
        s = p['state']; o['dmg'] = max(o['dmg'], p['damage']); o['first'] = max(o['first'], p['first_damage_in_ms'])
        if s == 'accepted': o['acc'] = t
        elif s not in ('issued', 'fired'): o['end'] = t; o['state'] = s; o['reason'] = p['reason']
    return os.path.basename(path)[:-7], list(out.values())
def main():
    args = [a for a in sys.argv[1:] if a[0] != '-']; by = '--spec' in sys.argv
    print('archive\tentry\tname\trole' + ('\tspec' if by else '') + '\tgiven\taccepted\tlanded\tmissed\t<0.5s\t0.5-2s\t2-5s\t>5s\tmissed_s\tagain\tin_3s\trefused')
    with Pool(5) as p:
        for a, orders in p.imap(load, args):
            rows = C.defaultdict(C.Counter); prev = {}
            for o in orders:
                r = rows[(o['entry'], o['name'], o['role'], o['spec'] if by else '')]
                r['n'] += 1; r['acc'] += o['acc'] is not None; r['landed'] += o['state'] == 'landed'
                k = (o['run'], o['party'], o['bot'], o['guid']); q = prev.get(k)
                if q and q['state'] in ('missed', 'refused') and o['role'] != 'hold': r['again'] += 1; r['in3'] += o['t0'] - q['end'] <= 3000
                prev[k] = o
                if o['state'] == 'missed' and o['role'] != 'hold':
                    s = (o['end'] - o['t0']) / 1000; r['missed'] += 1; r['ms'] += s; r[0 if s < .5 else 1 if s < 2 else 2 if s < 5 else 3] += 1
                if o['state'] == 'refused': r['refused ' + o['reason']] += 1
            for k, r in sorted(rows.items(), key=lambda x: -x[1]['missed'] - sum(v for n, v in x[1].items() if str(n).startswith('refused'))):
                ref = ' '.join(f'{n[8:]}={v}' for n, v in r.items() if str(n).startswith('refused'))
                print(a, k[0], k[1], k[2], *([k[3]] if by else []), r['n'], r['acc'], r['landed'], r['missed'], r[0], r[1], r[2], r[3], round(r['ms']), r['again'], r['in3'], ref, sep='\t')
if __name__ == '__main__': main()
