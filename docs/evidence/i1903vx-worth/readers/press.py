#!/usr/bin/env python3
"""press.py OUT.pkl FILE.sqlite[:PREFIX]|LOG.pkl...: every press of every defensive, external, self heal and group cooldown (`defs.py`) of both sides, measured one way:
second, member, health before, what landed in the next 1.5 and 5 s and while it stands (percent of maximum health, as it would have landed without the press), what of
it the press took off (its share, what its absorb took, what it healed), how many creatures the party struck, and the best such stretch within its recovery."""
import sys,pickle,sqlite3,os,bisect,collections as C
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from defs import D
SN={71:'warrior arms',261:'rogue subtlety',260:'rogue outlaw',263:'shaman enhancement',65:'paladin holy',257:'priest holy',104:'druid guardian',62:'mage arcane',266:'warlock demonology',268:'monk brewmaster',250:'deathknight blood',103:'druid feral',264:'shaman restoration',262:'shaman elemental',258:'priest shadow',66:'paladin protection',255:'hunter survival'}
GROUP={'group'}
BY=C.defaultdict(list)
for i,x in D.items():
    for a in x['au']: BY[a].append(i)
class Key:
    """hits[m]: (t, percent, magic, area, melee, absorbs {spell: pct}, health after, killed, source); casts: (t, m, button, target); heals[m]: (t, spell, pct, by); strikes: (t, target)"""
    def __init__(s,name,side,route,level,end): s.name,s.side,s.route,s.level,s.end=name,side,route,level,end; s.spec={}; s.hits=C.defaultdict(list); s.casts=[]; s.up=C.defaultdict(list); s.heals=C.defaultdict(list); s.strikes=[]; s.hp=C.defaultdict(list); s.immune=C.defaultdict(list); s.deaths=[]; s.party=0
def logkey(f):
    d=pickle.load(open(f,'rb')); T=d['T']; pl=d['pl']; z=d['zero']; fs=lambda e:(e['timestamp']-z)/1000; ab=d['ab']
    k=Key(d['ref'],'log',d['ref'],0,max(fs(e) for e in T['Casts','Friendlies']))
    for i,p in pl.items(): k.spec[i]=p['spec'].replace('-',' ').lower()
    mx={}
    for t in ('Casts','DamageTaken','Healing'):
        for e in T.get((t,'Friendlies'),[]):
            w=e.get('targetID') if e.get('resourceActor')==2 else e.get('sourceID')
            if w in pl and (e.get('maxHitPoints') or 0)>1000: k.hp[w].append((fs(e),100*(e.get('hitPoints') or 0)/e['maxHitPoints'])); mx[w]=e['maxHitPoints']
    for v in k.hp.values(): v.sort()
    sch=lambda a:int((ab.get(a) or {}).get('type') or 0) if isinstance(ab.get(a),dict) else 0
    for e in T['DamageTaken','Friendlies']:
        m=e.get('targetID')
        if m not in pl or e['type']!='damage': continue
        M_=e.get('maxHitPoints') or mx.get(m) or 1; M_=mx.get(m,1) if M_<=1000 else M_; a=e.get('abilityGameID'); src=e.get('sourceID')
        if src in pl and a!=6940: continue
        got=(e.get('amount') or 0)+(e.get('absorbed') or 0)+(e.get('blocked') or 0); s=sch(a)
        if e.get('hitType')==10 or got<=0: k.immune[m].append((fs(e),100*(e.get('unmitigatedAmount') or 0)/M_)); continue
        k.hits[m].append((fs(e),100*got/M_,s not in(0,1),bool(e.get('isAoE')),a==1,{},100*(e.get('hitPoints') or 0)/M_,0,a))
    for e in T.get(('Healing','Friendlies'),[]):
        m=e.get('targetID')
        if m not in pl: continue
        M_=mx.get(m,1); a=e.get('abilityGameID'); q=100*(e.get('amount') or 0)/M_
        k.heals[m].append((fs(e),a,q,e.get('sourceID'),e['type']=='absorbed'))
    for e in T['Casts','Friendlies']:
        if e['type']=='cast' and e.get('sourceID') in pl and e.get('abilityGameID') in D: k.casts.append((fs(e),e['sourceID'],e['abilityGameID'],e.get('targetID')))
    for e in T['Buffs','Friendlies']:
        if e.get('abilityGameID') in BY and e['type'] in('applybuff','removebuff') and e.get('targetID') in pl: k.up[e['targetID'],e['abilityGameID']].append((fs(e),e['type']=='applybuff'))
    k.strikes=sorted((fs(e),(e.get('targetID'),e.get('targetInstance',0))) for e in T['DamageDone','Friendlies'] if (e.get('amount') or 0)>0)
    k.deaths=[(fs(e),e['targetID'],e.get('killingAbilityGameID')) for e in T['Deaths','Friendlies'] if e.get('targetID') in pl]
    return [k]
def ours(f):
    f,_,px=f.partition(':'); c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); c.text_factory=lambda b:b.decode('utf8','replace'); K={}; G={}
    end=dict(c.execute('select instance_id,max(t) from damage_done group by 1'))
    for q,i,s0,rt,lv,e1 in c.execute('select id,instance_id,started_ms,route,level,ended_ms from keystone_run').fetchall():
        k=Key(f'{px or os.path.basename(f)[:-7]}-{i}','ours',rt.replace('log-','') if rt else '',lv,((e1 or end.get(i,s0))-s0)/1000); k.s0=s0; k.inst=i; K[i]=k
        for g,sp in c.execute('select guid,spec from keystone_member where keystone_run=?',(q,)): k.spec[g]=SN.get(sp,str(sp)); G[g]=k
    mx={}
    for t,i,g,sp,sc,kd,oc,og,hr,ov,a,abs_,bl,hp,m,kl,src in c.execute('select d.t,instance_id,d.guid,spell,school,kind,outcome,original,health_removed,overkill,absorbed,absorbs,blocked,hp,max_hp,killed,u.entry from damage_taken d left join unit u on u.id=d.source order by d.t'):
        k=K.get(i)
        if not k or not m: continue
        t=(t-k.s0)/1000; mx[g]=m
        if src==0 and sp!=6940: continue
        if oc in('immune',): k.immune[g].append((t,100*(og or 0)/m)); continue
        got=(hr or 0)+(a or 0)+(bl or 0)
        if got<=0: continue
        A_={}
        for p in (abs_ or '').split(','):
            if ':' in p: s,v=p.split(':')[:2]; A_[int(s)]=A_.get(int(s),0)+100*int(v)/m
        k.hits[g].append((t,100*got/m,(sc or 0)not in(0,1),kd!='melee' and sp in AREAS,kd=='melee',A_,100*(hp or 0)/m,kl,sp or 1)); k.hp[g].append((t-.001,100*(hp or 0)/m))
        if kl: k.deaths.append((t,g,sp or 1,src))
    for i,t,g,h,m in c.execute('select instance_id,t,guid,hp,max_hp from member_sample where max_hp>0'):
        if i in K: K[i].hp[g].append(((t-K[i].s0)/1000,100*h/m))
    H='('+','.join(str(h) for x in D.values() for h in x['heal'])+')'
    for i,t,u,sp,ef,m in c.execute(f'select instance_id,t,u.low,spell,effective,target_max_hp from heal_done join unit u on u.id=target where spell in {H}'):
        if i in K and m and u in K[i].spec: K[i].heals[u].append(((t-K[i].s0)/1000,sp,100*(ef or 0)/m,None,False))
    au='('+','.join(map(str,BY))+')'; seen=C.defaultdict(list)
    for i,t,g,sp,w,cs in c.execute(f'select instance_id,t,guid,spell,what,caster from member_aura where what in(0,1,2) and spell in {au} order by t'):
        if i not in K: continue
        t=(t-K[i].s0)/1000; k=K[i]
        if w==2: k.up[g,sp].append((t,False)); continue
        k.up[g,sp].append((t,True)); own=cs is None or cs==g
        for b in BY[sp]:
            if own and D[b]['k'] not in('ext',) and (w==0 or D[b]['k']=='absorb'): seen[i,g,b].append(t)
    import json
    for t,g,p,ft in c.execute("select t,guid,payload,feature||'/'||type from event_row where (feature='rotation' and type in('cast','cast_verified','external_cast','cast_unverified','defensive_order','wall_free')) or (feature='cooldown' and type='cast') or (feature='controller' and type='guard_spent') or (feature='consumable' and type='used')"):
        k=G.get(g)
        if not k: continue
        j=json.loads(p); sp=j.get('spell')
        if sp in D and (ft!='rotation/defensive_order' or 1): seen[k.inst,g,sp].append((t-k.s0)/1000)
    for (i,g,b),v in seen.items():
        k=K[i]; last=-99
        if D[b]['au']-{b} and D[b]['k']!='ext':
            pass
        for t in sorted(v):
            if t-last>(20 if D[b]['cd']>=60 else max(2.5,min(8,D[b]['cd']*.3))): k.casts.append((t,g,b,None)); last=t
    for i,t,x in c.execute('select instance_id,t,target from damage_done where amount>0 order by t'):
        if i in K: K[i].strikes.append(((t-K[i].s0)/1000,x))
    for k in K.values():
        for v in k.hp.values(): v.sort()
    return list(K.values())
AREAS=pickle.load(open('/tmp/i1903si/areas.pkl','rb')) if os.path.exists('/tmp/i1903si/areas.pkl') else set()
def bears(x,h): return x['on']=='all' or (x['on']=='magic' and h[2]) or (x['on']=='area' and h[3]) or (x['on']=='melee' and h[4]) or (x['on']=='phys' and not h[2])
def rows(k):
    st=[s[0] for s in k.strikes]; T={m:[h[0] for h in v] for m,v in k.hits.items()}; k.casts=[c for c in k.casts if c[2]!=471195 or 1]
    # seconds of fight: a strike of the party within 3 s
    sec=set()
    for t in st:
        if 0<=t<=k.end: sec.add(int(t))
    fight=sum(any((s+j) in sec for j in(-1,0,1)) for s in range(int(k.end)+1)); out=[]
    def loss(m,a,b,x):
        v=k.hits.get(m,[]); i=bisect.bisect_left(T.get(m,[]),a); s=0
        while i<len(v) and v[i][0]<b: s+=v[i][1] if bears(x,v[i]) else 0; i+=1
        return s
    P=C.defaultdict(list)
    for t,m,b,to in sorted(k.casts,key=lambda c:c[0]): P[m,b].append((t,to))
    for (m,b),v in P.items():
        x=D[b]
        for n,(t,to) in enumerate(v):
            if t<-1 or t>k.end: continue
            who=[to] if x['k']=='ext' and to in k.spec else list(k.spec) if x['k'].startswith('group') else [m]
            i=bisect.bisect_right(k.hp[m],(t,1e9))-1; hp=k.hp[m][i][1] if i>=0 else 100
            un=x['s']/(1-x['s']) if x['s']<1 else 0
            end=t+x['du']
            a=[u for q in x['au'] for u in k.up.get((m,q),[]) if u[0]>t+.3 and not u[1] and u[0]<=t+x['du']+8]
            if a: end=min(u[0] for u in a)
            all_=dict(on='all')
            l15=sum(loss(w,t,t+1.5,all_) for w in who); l5=sum(loss(w,t,t+5,all_) for w in who); b3=sum(loss(w,t-3,t,all_) for w in who); l3=sum(loss(w,t,t+3,all_) for w in who); g1=max([h[1] for w in who for h in k.hits.get(w,[]) if t<=h[0]<t+3 and not h[4]] or [0]); thp=None if not(x['k']=='ext' and to in k.spec) else (lambda v,j:v[j][1] if j>=0 else 100)(k.hp[to],bisect.bisect_right(k.hp[to],(t,1e9))-1); low=min([k.hp[w][max(0,bisect.bisect_right(k.hp[w],(t,1e9))-1)][1] for w in who if k.hp[w]] or [100]); boss=0; L=sum(loss(w,t,end+.05,x) for w in who)
            off=L*un; ld=sum(loss(w,t,t+8,all_) for w in who)
            ab=0
            if x['k']=='absorb':
                nx=v[n+1][0] if n+1<len(v) else 1e9
                if k.side=='ours': ab=sum(h[5].get(q,0) for h in k.hits[m] if t<=h[0]<=min(end+.05,nx) for q in x['au'])
                else: ab=sum(q[2] for q in k.heals[m] if t<=q[0]<=min(end+.05,nx) and q[1] in x['au'])
            if x['k']=='immune': ab=sum(q[1] for q in k.immune[m] if t<=q[0]<=end+.05)
            he=sum(q[2] for w in who for q in k.heals[w] if t-.05<=q[0]<=t+max(1,x['du'])+.3 and q[1] in x['heal'] and x['k']!='absorb')
            # the best stretch within its recovery, same length and same share (its own press taken back out)
            du=max(1.5,end-t); best=0; at=None; s=t+1
            while s<min(t+x['cd'],k.end) and x['k'] in('own','group','heal','item'):
                q=sum(loss(w,s,s+du,x if x['s'] else all_) for w in who)
                if q>best: best,at=q,s-t
                s+=1
            now=(L*(1+un)) if x['s'] else sum(loss(w,t,t+du,all_) for w in who)
            j0,j1=bisect.bisect_left(st,t-2),bisect.bisect_right(st,t+2); mobs=len({q[1] for q in k.strikes[j0:j1]})
            out.append(dict(key=k.name,side=k.side,route=k.route,level=k.level,spec=k.spec[m],m=m,b=b,n=x['n'],k=x['k'],t=t,hp=hp,l15=l15,l5=l5,l8=ld,b3=b3,l3=l3,g1=g1,thp=thp,low=low,to=to,L=L,off=off,ab=ab,he=he,now=now,best=best,at=at,mobs=mobs,end=end))
    return dict(name=k.name,side=k.side,route=k.route,level=k.level,end=k.end,fight=fight,spec=k.spec,deaths=k.deaths,taken={m:sum(h[1] for h in v) for m,v in k.hits.items()}),out
def one(f):
    out=[]
    for k in (logkey(f) if f.endswith('.pkl') else ours(f)): out.append(rows(k))
    return out
if __name__=='__main__':
    from multiprocessing import Pool
    with Pool(8) as p: R=[r for x in p.imap(one,sys.argv[2:]) for r in x]
    pickle.dump(R,open(sys.argv[1],'wb')); print(len(R),'keys',sum(len(r[1]) for r in R),'presses')
