"""gaps.py DB RUN WAVE.pkl...: the healer's seconds without a cast or global cooldown, -3 to +60 (or its death), by cause; the references by begin and end of cast."""
import sys; sys.path.insert(0,'rd')
from common import *
from names import N as DB2
from lib import ref
OFF={108271,79206,378081,33697,108287,57994,2825,265046,1295247}
def idle(busy,a,b):
    busy=sorted(busy); out=[]; t=a
    for s,e in busy:
        if s>t+0.35: out.append((t,min(s,b)))
        t=max(t,e)
        if t>=b: break
    if t<b-0.35: out.append((t,b))
    return [(x,y) for x,y in out if y>x]
for k,T0 in (("26582959",31),("27596246",37),("27700909",36)):
    r=ref(k); pl=r.players(); h=[a for a,p in pl.items() if p['role']=='healer'][0]; begin=None; B=[]; n=0
    for e in r.events('Casts','Friendlies',check=False):
        if e.get('sourceID')!=h or e.get('abilityGameID') in OFF: continue
        t=r.fs(e['timestamp'])-T0
        if e.get('type')=='begincast': begin=t
        elif e.get('type')=='cast':
            if e['abilityGameID'] in(73921,456366,114911,1267068+0): pass
            s=begin if begin is not None and t-begin<2.6 else t
            B.append((s,max(t,s+1.15))); begin=None
            if -3<=t<60: n+=1
    I=idle([b for b in B if b[1]>-3 and b[0]<60],-3,60); print(k,'idle',round(sum(y-x for x,y in I),1),'casts',n,[(round(x,1),round(y-x,1)) for x,y in I if y-x>1])
db,run=sys.argv[1:3]; c=sqlite3.connect(f'file:{db}?mode=ro',uri=True); TOT=C.Counter(); NG=C.Counter()
for f in sys.argv[3:]:
    for n,P in pickle.load(open(f,'rb')).items():
        T=P['T']; g=P['guid']['healer']; end=min([60]+[t for t,m,_ in P.get('deaths',[]) if m=='healer']); B=[]; E=[]; wasted=0; start=None; casts=0
        for t,fe,y,p in c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? order by t,id",(int(run),g,T-6000,T+62000)):
            d=json.loads(p); s=(t-T)/1000; kk=fe+'.'+y; E.append((s,kk,d))
            try: sp=int(d.get('spell') or 0)
            except Exception: sp=0
            if kk=='rotation.cast' and sp not in OFF and d.get('what')!='not_cast': B.append([s,s+1.15,sp]); casts+= -3<=s<end
            elif kk=='heal.cast': B.append([s,s+1.15,sp]) if not B or s-B[-1][0]>0.05 else None
            elif kk=='rotation.cast_verified' and sp not in OFF and B:
                # the verification follows the end of the cast by about 0.4 s
                if s-0.3-B[-1][0]<2.8: B[-1][1]=max(B[-1][1],min(s-0.4,B[-1][0]+2.6))
            # a heal repeated on the same target has no row of its own, only its verification
            if kk in('rotation.cast_verified','rotation.cast_unverified') and sp not in OFF and 'cancel' not in str(d.get('why')) and not any(s-3.2<q[0]<s and q[2] in(sp,{77472:8004}.get(sp)) for q in B): B.append([s-2.2,s-0.8,sp]); B.sort(key=lambda q:q[0]); casts+= -3<=s-2.2<end
            if kk=='avoid.hazard' and d.get('what')=='cancel_cast' and B: B[-1][1]=B[-1][0]; wasted+=1
        I=idle([(a,b) for a,b,_ in B],-3,end); Q=C.Counter()
        for a,b in I:
            why=set()
            for s,kk,d in E:
                if a-0.6<=s<=b+0.05:
                    w=d.get('what') or ''
                    if kk=='avoid.hazard' and w!='clear': why.add('ground')
                    elif kk=='spacing.posture' and w in('healer_spot','ranged'): why.add('spot walk')
                    elif kk=='steer.leg': why.add('leg '+d.get('caller',''))
                    elif kk=='rotation.cast_refused': why.add('refused '+d['result'][12:32])
                    elif kk=='heal.nothing': why.add('nobody low')
                    elif kk=='rotation.cast_unverified' and 'cancel' in str(d.get('why')): why.add('cancelled')
                    elif kk=='rotation.cast' and w=='not_cast': why.add('not_cast')
            c0=next((x for x in ('ground','cancelled','spot walk','leg chain_wait','leg chain_stand','leg run','not_cast','nobody low') if x in why),None) or (sorted(why)[0] if why else 'none')
            Q[c0]+=b-a; NG[c0]+=1
        TOT.update(Q); print(n,'to',round(end),'idle',round(sum(Q.values()),1),'cancelled',wasted,{k:round(v,1) for k,v in Q.most_common(6)})
print({k:(round(v,1),NG[k]) for k,v in TOT.most_common(14)})
