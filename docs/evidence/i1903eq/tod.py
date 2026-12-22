"""The Stagger pool at each Touch of Death of the cached +24 Brewmasters: the first tick after it against what was staggered since.
Pool = 20 x the unmitigated tick (a tick takes 1/20 of the pool)."""
import json,sys
S=sys.argv[1] if len(sys.argv)>1 else '/tmp/eq'
for code in('Rq8vjW6TXLaMwYPA','vR8tTGzc4XkYZJBN','GTX9FJpVA7yBbQYc'):
    o=json.load(open(f'{S}/ref-{code}.json')); D=json.load(open(f'{S}/dd-{code}.json'))
    tk=[(d['timestamp'],20*(d.get('unmitigatedAmount') or 0)) for d in o['dt'] if d['abilityGameID']==124255 and d['type']=='damage']
    st=[(h['timestamp'],h['amount']) for h in o['hl'] if h['type']=='absorbed' and h['abilityGameID']==115069]
    brew=[c['timestamp'] for c in o['cs'] if c['abilityGameID'] in(119582,) and c['type']=='cast']
    for d in D:
        if d['abilityGameID']!=322109 or d['type']!='damage': continue
        t=d['timestamp']; b=[x for x in tk if t-700<x[0]<=t]; a=[x for x in tk if t<x[0]<t+2200]
        if not b or not a: continue
        pre=b[-1][1]*.95+sum(v for ts,v in st if b[-1][0]<ts<=t); post=a[0][1]; since=sum(v for ts,v in st if t<ts<=a[0][0])
        if any(b[-1][0]<p<a[0][0] for p in brew): continue
        dm=d['amount']+(d.get('overkill') or 0)
        print(f"{code[:4]} {t:8} damage {d['amount']/1e6:.2f}M with overkill {dm/1e6:.2f}M  pool {pre/1e6:.2f}M -> {post/1e6:.2f}M, staggered since {since/1e6:.2f}M: removed {max(0,(pre+since-post))/1e6:.2f}M, 200% of damage {2*d['amount']/1e6:.2f}M, with overkill {2*dm/1e6:.2f}M")
