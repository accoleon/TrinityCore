# per boss/ability/spec: ours per party (ratio to ref expected per official reader style, count of hits) against 13 kills
import json,pickle,sys
from collections import defaultdict,Counter
db=sys.argv[1]; lvl=sys.argv[2]
K=json.load(open('/home/accoleon/.claude-personal/jobs/25936b7b/tmp/kills.json'))['kills']
P=pickle.load(open(db+'.pkl','rb')); P=[p for p in P if (p['inst']<=4)==(lvl=='20')]
SP={250:'DeathKnight-Blood',65:'Paladin-Holy',71:'Warrior-Arms',262:'Shaman-Elemental',261:'Rogue-Subtlety'}
S=['DeathKnight-Blood','Paladin-Holy','Rogue-Subtlety','Shaman-Elemental','Warrior-Arms']
NAME={}
B={3207:'The Hoardmonger',3208:'Sentinel of Winter',3209:'Nalorakk'}
import subprocess
ids=sorted({x[2]['spell'] for p in P for x in p['taken'] if x[2]['spell']})
try: NAME=json.load(open('names.json'))
except: NAME={}
miss=[i for i in ids if str(i) not in NAME]
for i in miss:
    o=subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','get','SpellName','--id',str(i)],capture_output=True,text=True).stdout
    import re
    m=re.search(r'Name[^\n]*?[:=]\s*"?([^"\n]+)',o); NAME[str(i)]=m.group(1).strip(' ",|') if m else o[:60] or '?'
json.dump(NAME,open('names.json','w'))
for e,bn in B.items():
    ps=[p for p in P if p['enc']==e]; L=sum((p['b']-p['a'])/1000 for p in ps)
    ours=defaultdict(lambda:defaultdict(lambda:[0,0]))
    trash=set()
    for p in ps:
        for t,g,d,x,y in p['taken']:
            a=d['original'] or 0
            if a<=0: continue
            n=NAME[str(d['spell'])] if d['spell'] else 'Melee'
            c=ours[(n,d['spell'],d['source_entry'])][SP[p['pl'][g][0]]]; c[0]+=1; c[1]+=a
    ref=defaultdict(lambda:defaultdict(list))
    for k in K:
        b=[b for b in k['bosses'] if b['name']==bn][0]
        for n in {x for k2 in K for b2 in k2['bosses'] if b2['name']==bn for x in b2['damage']}:
            for s in S:
                ev=b['damage'].get(n,{}).get(s,[]); ref[n][s].append((len(ev)/b['duration']*60, sum(a for _,a in ev)/b['duration']*60/1.1**(k['level']-int(lvl)))) if not 0 else 0
    print('=====',bn,'pulls',len(ps),'total s',round(L), 'per member per minute: hits, k damage; logs scaled 1.1/level: median [min max]')
    seen=set()
    for (n,sp,ent),v in sorted(ours.items()):
        print(f'{n[:24]:24} {sp} {ent}')
        for s in S:
            h,a=v.get(s,(0,0)); r=ref[n][s] if n in ref else [(0,0)]
            hs=sorted(x[0] for x in r); ds=sorted(x[1] for x in r)
            if h or any(hs): print(f'      {s[-10:]:10} ours {h/L*60:5.2f} {a/L*60/1e3:7.0f}k | logs hits {hs[len(hs)//2]:5.2f} [{hs[0]:.2f} {hs[-1]:.2f}] dmg {ds[len(ds)//2]/1e3:6.0f} [{ds[0]/1e3:.0f} {ds[-1]/1e3:.0f}] refrun {r[0][0]:.2f} {r[0][1]/1e3:.0f}')
