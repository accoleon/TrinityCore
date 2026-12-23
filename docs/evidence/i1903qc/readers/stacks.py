import sys,collections as C;sys.path.insert(0,'readers')
from mj import load
for d in('po','no'):
  tot=C.Counter()
  for P in load(d):
    m=P['mem'];usual={}
    for g in m:
        v=C.Counter(round(e[4]['max_hp'],-3) for e in P['ev'] if e[1]==g and e[3]=='taken' and e[4]['max_hp']>1)
        usual[g]=v.most_common(1)[0][0]
    # aura intervals of 1238801 from Hunger hits? use enemy_cast completions
    comp=[(e[0],e[4]['caster_guid']) for e in P['ev'] if e[3]=='enemy_cast' and e[4].get('spell')==1238801]
    for e in P['ev']:
        if e[2]=='death' and e[3]=='died':
            q=e[4];r=q['bot_max_hp']/usual[e[1]]
            n=sum(e[0]-20<=t<=e[0] for t,_ in comp)
            last=[h for h in P['ev'] if h[1]==e[1] and h[3]=='taken' and h[4].get('killed') and abs(h[0]-e[0])<.5]
            sp=last[-1][4]['spell'] if last else None
            tot[('n')]+=1;tot['casts>=1']+=n>=1;tot['casts>=2']+=n>=2
            tot[(sp,'c' if n else '-')]+=1
            print(d,P['s'],P['lv'],round(e[0],1),m[e[1]],q['killer_name'],sp,'max/usual %.2f'%r,'hunger casts done 20s',n)
  print(tot)
