from cmp import *
R,meta=norm_ref(); O=norm_ours()
NT=[x for x in O if x['cls']!='Monk']
CB={'Warrior':.93,'Rogue':.85,'Shaman':.775,'Druid':.875,'Monk':.82}
def grp(L,key,lab):
    G=collections.defaultdict(list)
    for x in L: G[key(x)].append(x)
    print('--',lab)
    for k in sorted(G,key=str): show(G[k],str(k))
# feast ordinal per spirit engagement
byS=collections.defaultdict(set)
for x in O: byS[(x['set'],x['run'],x['party'],x['sg'])].add(x['t0'])
ordn={}; per=[]
for k,v in byS.items():
    v=sorted(v); n=0; last=None
    for t in v:
        if last is not None and t-last>40000: per.append(n); n=0
        elif last is not None and t-last<4000: ordn[k+(t,)]=n; continue
        n+=1; ordn[k+(t,)]=n; last=t
    per.append(n)
print('ours Feasts per Spirit fight',sorted(collections.Counter(per).items()),'ref',{k:v['feasts'] for k,v in meta.items()})
for x in NT: x['ord']=ordn[(x['set'],x['run'],x['party'],x['sg'],x['t0'])]
grp(NT,lambda x:min(x['ord'],5),'by Feast ordinal')
grp(NT,lambda x:x['dead'],'dead')
grp(NT,lambda x:round(min(1,(x['mr'])),1),'by lowest max health')
grp(NT,lambda x:'hp0<%.1f'%(int((x['hp0'] or 0)*5)/5+.2),'hp0')
def dr(x): 
    r=x['raw']/max(1,x['n']-x['miss'])*BASE[x['cls']]/309333/CB[x['cls']]; return 'DR>=25%' if r<.75 else 'DR10-25' if r<.9 else 'none'
full=[x for x in NT if x['n']-x['miss']>=4]
grp(full,dr,'own mitigation (>=4 ticks landed)')
for c in ('Warrior','Rogue','Shaman','Druid'): print(c,collections.Counter(dr(x) for x in full if x['cls']==c), 'deaths',collections.Counter(dr(x) for x in full if x['cls']==c and x['dead']))
# heal sources
h=collections.Counter(); hr=collections.Counter()
for x in NT:
    t0=x['t0']-300
    for t,e,n,s in x['r']['heal']:
        if t0<=t<=t0+5300: h[(('H' if n.startswith('Kuk') else 'self' if True else ''),s)]+=e/BASE[x['cls']]/len(NT)
ref=[x for x in R if x['run']=='26582959' and x['role']!='tank']
import json
for x in ref:
    t0=x['r']['t0']-300
    for e in x['r']['heal']:
        if e['type']=='heal' and t0<=e['timestamp']<=t0+5300: hr[('H' if e.get('sourceID')==3 or e.get('sourceID') not in(1,2,4,5) else 'self',e.get('abilityGameID'))]+=e['amount']/x['M']/len(ref)
print('heal ours',[(a,round(b,3)) for a,b in h.most_common(22)]); print('heal ref',[(a,round(b,3)) for a,b in hr.most_common(22)])
# ref absorb sources
ab=collections.Counter()
for x in ref:
    t0=x['r']['t0']-300
    for e in x['r']['heal']:
        if e['type']=='absorbed' and t0<=e['timestamp']<=t0+5300 and e.get('extraAbilityGameID')==1238725: ab[e.get('abilityGameID')]+=e['amount']/x['M']/len(ref)
print('ref absorb',[(a,round(b,3)) for a,b in ab.most_common()])
