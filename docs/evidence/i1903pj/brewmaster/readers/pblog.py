import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pj/tree/docs/evidence/i1903or/readers')
from lib import *
import sqlite3,json,statistics as S,bisect,glob
refs=[]
for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    j=json.load(open(f))
    if any(p['spec']=='Brewmaster' for p in j['roster']) and j['wcl'].get('report'): refs.append((str(j['run_id']),j['mythic_level']))
print(refs)
Q=lambda v:'/'.join(str(round(sorted(v)[min(len(v)-1,int(len(v)*p))])) for p in(.1,.25,.5,.75,.9))
def show(lab,rows,gaps,mins):
    if not rows: return
    print(f"{lab:10} n {len(rows):4d} per min {len(rows)/mins:.1f} health {Q([x[0] for x in rows])} pool {Q([x[1] for x in rows])}"); 
    for a,b in((0,60),(60,80),(80,95),(95,101)):
        v=[x[1] for x in rows if a<=x[0]<b]; print(f"      health {a}-{b}: {len(v)/len(rows):.2f} pool {Q(v) if v else ''}")
    hi=[x for x in rows if x[0]>=85]; print('      at 85+ pool>=200:',round(sum(x[1]>=200 for x in hi)/max(1,len(hi)),2),'gap since last cast at those',Q([x[2] for x in hi if x[2] is not None] or [0]),'| at <70 gap',Q([x[2] for x in rows if x[0]<70 and x[2] is not None] or [0]))
def logside(ref):
    r=mc.resolve_ref(ref,cache); tk=next((g for g,p in r.players().items() if p['role']=='tank'),None)
    hp=[];ti=[]
    for k in('DamageTaken','Healing'):
        for e in r.events(k,'Friendlies',check=False):
            if e.get('targetID')!=tk: continue
            if e.get('resourceActor')==2 and e.get('maxHitPoints'): hp.append((r.fs(e['timestamp']),100*e['hitPoints']/e['maxHitPoints'],e['maxHitPoints']))
            if k=='DamageTaken' and e['abilityGameID']==124255: ti.append((r.fs(e['timestamp']),e.get('unmitigatedAmount') or e.get('amount',0)+(e.get('absorbed') or 0)))
    hp.sort();ti.sort();H=[x[0] for x in hp];T=[x[0] for x in ti]; rows=[];last=None
    cs=sorted(r.fs(e['timestamp']) for e in r.events('Casts','Friendlies',check=False) if e['type']=='cast' and e.get('sourceID')==tk and e['abilityGameID']==119582)
    for t in cs:
        i=bisect.bisect_left(H,t)-1; j=bisect.bisect_left(T,t)-1
        if i<0 or j<0 or t-H[i]>1 or t-T[j]>1.2: last=t; continue
        rows.append((hp[i][1],100*20*ti[j][1]/hp[i][2],t-last if last else None,t)); last=t
    # minutes with stagger ticking
    mins=len({int(x) for x in T})/60
    return rows,mins,hp,ti
if __name__=='__main__':
    allr=[];am=0
    for ref,l in refs:
        try: rows,m,_,_=logside(ref)
        except Exception as e: print(ref,'no',repr(e)[:90]); continue
        show(f'{ref}+{l}',rows,None,m); allr+=rows; am+=m
        if ref=='24460440': print('   24460440 first gather', [(round(x[3]-8.8,1),round(x[0]),round(x[1])) for x in rows if x[3]<140])
    show('ALL',allr,None,am)
