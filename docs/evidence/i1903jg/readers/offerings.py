"""offerings.py: the gathering uses of each party in order (second:spawn), those before the last creature of route pull 12 died, and the puller's choices after it (gate.pick: spawn, yards, cost; the nearest spawn's)"""
import budget as B, json
urn=lambda s:12190010<=s<=12190015
for P in B.load():
    p12=P['B'][1]; boss=P['B'][2]; u=[]; pk=[]; tb=0
    for t,g,k,p in P['E']:
        if t>boss: break
        if k=='gate.use' and p.get('result')=='used' and p['spawn'] not in [x[1] for x in u]: u.append((round(t),p['spawn']))
        if k=='gate.pick' and t>p12-5 and (not pk or pk[-1][1]!=p['spawn'] or t-pk[-1][0]>25): pk.append((round(t),p['spawn'],round(p['yd']),p['cost'],p['costs']))
        tb+=k=='gate.turned_back'
    G=[x for x in u if not urn(x[1])]; print(f"{P['s']} +{P['lv']} pull 12 dead {p12:.0f}, boss {boss:.0f}; before: {[f'{t}:{s-11000000}' for t,s in G if t<=p12]} after: {[f'{t}:{s-11000000}' for t,s in G if t>p12]}; urns {[t for t,s in u if urn(s)]}; turned back {tb}")
    for x in pk:
        c={int(z.split(':')[0]):z.split(':')[1:] for z in x[4].split()}
        print('      ',x[0],'chose',x[1]-11000000 if x[1]<12e6 else 'urn',x[2],'yd cost',x[3],'| of',{(k-11000000 if k<12e6 else 'u%d'%(k%100)):f'{v[1]}yd/{v[0]}' for k,v in c.items() if k<12e6})
