import sys;sys.path.insert(0,'/tmp/gy')
from g import *
import statistics as S,collections as C
d=C.defaultdict(list);dz=C.Counter();o=C.Counter();sec=[]
for q in gathers(2):
    tk=q['tank'];R=q['R'];b=[t for t,g,k,x,y,z in R if k=='pull.chain' and z['result']=='begin' and t>=q['t0']-1]
    if not b: continue
    for t,g,k,x,y,z in R:
        if g==tk and k=='damage.taken' and z['kind']=='melee' and b[0]<t<b[0]+60:
            o['front' if z['front'] else 'behind',z['outcome']]+=1
            if z['outcome'] in('normal','crit'): d['front' if z['front'] else 'behind'].append(z['staggered']/max(1,z['health_removed']+z['absorbed']))
        if g==tk and k=='metrics.aura' and z.get('spell') in(1604,50259): dz[z['what']]+=1
    s=[(round(t-b[0],1),z['regroup'],round(z['seconds'],1),z['result']) for t,g,k,x,y,z in R if k=='pull.secure' and z['result']!='begin' and b[0]<t<b[0]+45]
    if s: sec.append((q['run'],q['party'],q['i'],s))
print({k:(len(v),round(S.median(v),2)) for k,v in d.items()},'daze',dz,o)
for s in sec: print(s)
