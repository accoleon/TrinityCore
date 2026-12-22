exec(open('ana2.py').read().split("rc=collections")[0])
import statistics as st
up=collections.defaultdict(set); hp={}; sp=3955; res=collections.Counter(); pts=[]; lastinf=-1e9
for i,e in enumerate(ev):
    a=e.get('abilityGameID'); t=e.get('targetID')
    if 'hitPoints' in e:
        who=e['sourceID'] if e.get('resourceActor')==1 else t
        hp[who]=(e['timestamp'],e['hitPoints']/max(1,e['maxHitPoints']))
        if who==8: sp=e['spellPower'] or sp
    if e['type']=='applybuff' and a in(53563,1244893,1245369,156910): up[t].add(a)
    if e['type']=='removebuff' and a in(53563,1244893,1245369,156910): up[t].discard(a)
    if e['type'] in('applybuff','refreshbuff') and a==157128:
        res[tuple(sorted(up[t])),t]+=1
        if e.get('absorb') and t in hp and e['timestamp']-hp[t][0]<200: pts.append((round(hp[t][1],2),round(e['absorb']/(sp*.225),2)))
print(res)
b=collections.defaultdict(list)
for h,x in pts: b[int(h*10)].append(x)
for k in sorted(b): print(k/10,len(b[k]),sorted(b[k])[::max(1,len(b[k])//8)])
# holy decisions: state before each cast
inf=False; dp=False; n=collections.Counter(); prev=None
low=lambda ts: min([v[1] for v in hp.values()] or [1])
inft=collections.Counter()
allhp={}
for e in ev:
    a=e.get('abilityGameID')
    if e['type']=='cast' and e['sourceID']==8 and a in(20473,19750,82326,275773,1241413,415091,85673,432459,432472): n[nm[a],'inf' if inf else '-','DP' if dp else '-']+=1; 
    if a==54149 and e['targetID']==8: inf=e['type'] in('applybuff','refreshbuff','removebuffstack')
    if a==223819 and e['targetID']==8: dp=e['type']!='removebuff'
for k,v in sorted(n.items()): print(k,v)
