"""steady running speed of every logged tank over the whole key, from position samples 0.4-1.5 s apart that lie on a line, by Death's Advance"""
import pickle,glob,json,math
from collections import Counter
ci=json.load(open('ci.json')); nm=None
for f in glob.glob('log-*.pkl'):
    r=pickle.load(open(f,'rb')); tk=[k for k,v in r['spec'].items() if v=='Blood'][0]; a=r['a']; P={}
    for dt in('DamageDone','DamageTaken','Casts','Healing'):
        for e in r['ev'][dt]:
            if 'x' in e and (e['sourceID'] if e.get('resourceActor')==1 else e.get('targetID'))==tk: P[(e['timestamp']-a)/1000]=(e['x']/100,e['y']/100)
    T=sorted(P); on=[(e['timestamp']-a)/1000 for e in r['ev']['Buffs'] if e['abilityGameID']==48265 and e['type']=='applybuff']; off=[(e['timestamp']-a)/1000 for e in r['ev']['Buffs'] if e['abilityGameID']==48265 and e['type']=='removebuff']
    iv=[(x,min([y for y in off if y>x] or [x+10])) for x in on]
    oth=[(e['timestamp']-a)/1000 for e in r['ev']['Buffs'] if e['abilityGameID'] in(212552,192082,77764,106898,434029) and 'apply' in e['type']]
    H={0:Counter(),1:Counter()}
    for i in range(2,len(T)):
        p,q,s=T[i-2],T[i-1],T[i]
        if s-p<0.6 or s-p>1.6 or min(q-p,s-q)<0.2: continue
        d=math.dist(P[p],P[q])+math.dist(P[q],P[s]); st=math.dist(P[p],P[s])
        if d<4 or st/d<0.995: continue
        v1,v2=math.dist(P[p],P[q])/(q-p),math.dist(P[q],P[s])/(s-q)
        if abs(v1-v2)>0.35: continue
        if any(0<=p-o<12 for o in oth): continue
        u=[any(x<=t<=y for x,y in iv) for t in(p,s)]
        if u[0]==u[1]: H[u[0]][round(d/(s-p),1)]+=1
    print(r['code'],'speed rating',ci.get(r['code'],{}).get('speed'),'| no DA',H[0].most_common(6),'| DA',H[1].most_common(6))
