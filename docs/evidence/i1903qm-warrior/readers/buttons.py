from lib import *
B={118038:'Die by the Sword',386208:'Defensive Stance',190456:'Ignore Pain',23920:'Spell Reflection',97462:'Rallying Cry',202168:'Impending Victory',383762:'Bitter Immunity',6544:'Heroic Leap',100:'Charge',3411:'Intervene',107574:'Avatar',446035:'Bladestorm',227847:'Bladestorm',18499:'Berserker Rage',386164:'Battle Stance'}
Q=('Die by the Sword','Defensive Stance','Battle Stance','Ignore Pain','Spell Reflection','Rallying Cry','Impending Victory','Heroic Leap','Charge','Intervene','Avatar','Bladestorm')
KEEP=('Die by the Sword','Defensive Stance','Spell Reflection','Rallying Cry','Impending Victory')
def big(H,t,nm):
    # the largest abilities of the 6 s after (or 2 s before)
    a=C.Counter(); [a.update({nm(s_):v}) for tt,s_,v in H if t<=tt<=t+6]
    return a.most_common(1)[0] if a else None
print('LOGS'); allA=C.defaultdict(C.Counter); hp0=C.defaultdict(list); nmz={}
for L in LOGS:
    r=mc.resolve_ref(L,cache); pl=r.players(); act,ab=r.master(); w=[g for g,p in pl.items() if 'Arms' in p['spec']][0]
    nm=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(a)) or str(a); nmz.update({k:nm(k) for k in ab})
    P=r.positions()[f'{w}.0']; end=P[-1][0]
    H=[(r.fs(e['timestamp']),e['abilityGameID'],(e.get('amount',0) or 0)+(e.get('absorbed',0) or 0)) for e in r.events('DamageTaken','Friendlies',check=False) if e.get('targetID')==w]
    last={}; c=C.Counter()
    for e in r.events('Casts','Friendlies',check=False):
        if e.get('sourceID')!=w or e.get('type')!='cast': continue
        n=nm(e['abilityGameID']); t=r.fs(e['timestamp'])
        if n not in Q or t-last.get(n,-9)<1: continue
        last[n]=t; c[n]+=1
        if n in KEEP and L in LOGS[:4]:
            b=big(H,t,nm); allA[n][b[0] if b else 'nothing']+=1; z=[x for x in P if x[0]<=t][-1:]; hp0[n].append(100*z[0][4]/max(1,z[0][5]) if z else 100)
    # health low points
    lows=sum(1 for a,b in zip(P,P[1:]) if b[5] and b[4]/b[5]<.3<=a[4]/max(1,a[5]))
    print(L,{n:round(c[n]*1500/end,1) for n in Q},'| below 30% health',lows)
for n in KEEP: print('  log',n,'hp med',med(hp0[n]),'under 50%%: %d of %d'%(sum(x<50 for x in hp0[n]),len(hp0[n])),allA[n].most_common(9))
O=C.defaultdict(C.Counter); hpo=C.defaultdict(list); R=C.defaultdict(list); lw=[]
for p in OURS:
  for d,rn,i,st,en,m in keys(p):
    w=next(g for g,x,_,_ in m if x==71); H=[((t-st)/1000,s_ or 0,v) for t,s_,v in d.execute('select t,spell,coalesce(health_removed,0)+coalesce(absorbed,0) from damage_taken where run_id=? and guid=? and t between ? and ? order by t',(rn,w,st,en))]
    P=[((t-st)/1000,h) for t,h in d.execute('select t,hp*100.0/max_hp from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,w,st,en))]; T=[x[0] for x in P]
    lw.append(sum(1 for a,b in zip(P,P[1:]) if 0<b[1]<30<=a[1])); last={}; c=C.Counter()
    ev=[(t,json.loads(pl).get('spell')) for t,pl in d.execute("select t,payload from event_row where run_id=? and guid=? and t between ? and ? and type in('cast_verified','move_ability') and (type='cast_verified' or payload like '%\"result\":\"ok\"%') order by t",(rn,w,st,en))]
    ev+=[(t,s_) for t,s_ in d.execute('select t,spell from member_aura where run_id=? and guid=? and t between ? and ? and what=0 and spell in(118038,386208,23920)',(rn,w,st,en))]
    for t,s_ in sorted(ev):
        n=B.get(s_); t=(t-st)/1000
        if not n or t-last.get(n,-9)<1.5: 
            if n: last[n]=t
            continue
        last[n]=t; c[n]+=1
        if n in KEEP:
            b=big(H,t,lambda a:nmz.get(a,str(a))); O[n][b[0] if b else 'nothing']+=1; k=bisect.bisect_right(T,t)-1; hpo[n].append(P[k][1] if k>=0 else 100)
    for n in Q: R[n].append(c[n]*1500000/(en-st))
print('OURS median per 1500 s',{n:med(R[n]) for n in Q},'below 30% health per key',med(lw),lw)
for n in KEEP: print('  ours',n,'hp med',med(hpo[n]),'under 50%%: %d of %d'%(sum(x<50 for x in hpo[n]),len(hpo[n])),O[n].most_common(9))
