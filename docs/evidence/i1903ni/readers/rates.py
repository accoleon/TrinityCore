"""rates.py LOGS.pkl OURS.pkl: The Hoardmonger's damage per ability: unreduced value of a hit, what a member loses, hits a cycle, per role; the logs above, our pulls below."""
import sys, pickle, collections as C, statistics as S
L = pickle.load(open(sys.argv[1], 'rb')); O = pickle.load(open(sys.argv[2], 'rb'))
N = {1234681: 'Ravenous Bellow', 1235125: 'Hearty Bellow', 1234734: 'Spoiled Supplies', 1234846: 'Toxic Spores', 1245593: 'Putrid Burst', 1234021: 'Earthshatter', 1235129: 'Bonespike Slam', 1235405: 'Bonespiked', 1: 'melee', 0: 'melee'}
def show(tag, dur, rows, casts):
    print(f'== {tag} {dur:.0f} s')
    by = C.defaultdict(list)
    for r in rows: by[r['ab']].append(r)
    for a, v in sorted(by.items(), key=lambda x: -sum(r['loss'] for r in x[1])):
        raw = [r['raw'] for r in v if r['raw']]; q = sorted(raw)
        sp = C.Counter(); n = C.Counter()
        for r in v: sp[r['spec']] += r['loss'] + r['abs']; n[r['spec']] += 1
        print(f"  {N.get(a, a):17} n {len(v):4} raw med {S.median(raw) if raw else 0:9.0f} p10 {q[len(q)//10] if q else 0:9.0f} p90 {q[-len(q)//10] if q else 0:9.0f} | taken+absorbed {sum(r['loss']+r['abs'] for r in v)/dur/1000:6.1f} k/s, health {sum(r['loss'] for r in v)/dur/1000:6.1f} | " + ' '.join(f'{s}:{n[s]}/{sp[s]/dur/1000:.1f}' for s in sorted(sp)))
for r in L:
    rows = [dict(ab=e['abilityGameID'], spec=r['spec'].get(e['targetID'], '?'), raw=e.get('unmitigatedAmount', 0), loss=e.get('amount', 0), abs=e.get('absorbed', 0)) for e in r['taken'] if e['abilityGameID'] in N and e['abilityGameID'] > 1 and e['targetID'] in r['spec']]
    show(r['run'], r['hi'] - r['lo'], rows, 0)
SP = {250: 'Blood', 65: 'Holy', 261: 'Subtlety', 71: 'Arms', 262: 'Elemental'}
for p in O:
    rows = [dict(ab=e[6]['spell'], spec=SP.get(p['mem'][e[1]][2], str(p['mem'][e[1]][2])), raw=e[6]['original'], loss=e[6]['health_removed'], abs=e[6]['absorbed'] + e[6].get('own_absorbed', 0) * 0) for e in p['ev'] if e[2] == 'damage' and e[3] == 'taken' and e[6].get('source_entry') == 241812]
    show(f"{p['party']} {p['enc']} {p['res']}", p['dur'], rows, 0)
