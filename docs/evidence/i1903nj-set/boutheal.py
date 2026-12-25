"""What a member receives while it bleeds of Razor Dive (bouts of 8 ticks or more, or ended by its death): % of its health by the healer, itself, the others; lowest health. Logs, then ours (argv: db run)."""
import sys,collections,sqlite3,statistics as st
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
DB,RUN=sys.argv[1],int(sys.argv[2])
def cut(v):
    v.sort(); cur=[]; out=[]
    for q in v+[1e9]:
        if cur and q-cur[-1]>2.5:
            if len(cur)>=8: out.append((cur[0],cur[-1]))
            cur=[]
        cur.append(q)
    return out
def show(tag,rows,names):
    if not rows: return
    m=lambda i:st.mean([r[i] for r in rows])
    S=collections.Counter()
    for r in rows: S.update(r[6])
    n=len(rows)
    print(f"{tag:24s} bouts {n:3d} healer {m(0):4.0f}% self {m(1):4.0f}% others {m(2):4.0f}% all {m(0)+m(1)+m(2):4.0f}% | taken {m(3):4.0f}% | lowest hp median {st.median([r[4] for r in rows]):3.0f}% | first healer heal after {st.median([r[5] for r in rows]):.1f} s |",' '.join(f"{k[0]}{names(k[1])}:{v/n:.0f}" for k,v in S.most_common(12)))
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); tank=x.by_role('tank')[0]; h=(x.by_role('healer') or x.by_role('heal'))[0]; f=lambda e:x.fs(e['timestamp']); act=x.master()[0]
    try: ab=x.master()[1]
    except Exception: ab={}
    owner={a:(act[a].get('petOwner') or a) for a in act}
    ev=collections.defaultdict(list); mx={}
    T=x.events('DamageTaken','Friendlies',0,260,check=False); H=x.events('Healing','Friendlies',0,260,check=False)
    for e in T:
        if e.get('maxHitPoints',0)>5e5: mx[e['targetID']]=e['maxHitPoints']
        if e.get('abilityGameID')==1238439 and e['targetID']!=tank: ev[e['targetID']].append(f(e))
    rows=[]
    for m,v in ev.items():
        for a,b in cut(v):
            hs=[e for e in H if e['targetID']==m and a-1<=f(e)<=b]; g=[0,0,0]; S=collections.Counter(); first=9.9
            for e in hs:
                o=owner.get(e.get('sourceID'),e.get('sourceID')); i=0 if o==h else 1 if o==m else 2; am=100*e.get('amount',0)/mx[m]; g[i]+=am; S[('HSO'[i],e['abilityGameID'])]+=am
                if i==0 and first>9: first=f(e)-a
            tk=[e for e in T if e['targetID']==m and a-1<=f(e)<=b]
            low=min([100*e['hitPoints']/e['maxHitPoints'] for e in tk if e.get('maxHitPoints',0)>5e5] or [100])
            rows.append((*g,sum(100*(e.get('amount',0)+0*e.get('absorbed',0))/mx[m] for e in tk),low,first,S))
    nm=lambda s:str(ab.get(s,'?')).replace(' ','')+str(s)
    show('log '+r,rows,nm)
c=sqlite3.connect('file:%s?mode=ro'%DB,uri=True); GU={(l if e==0 else None):i for i,e,l in c.execute('select id,entry,low from unit where entry=0')}
for rt, in c.execute('select distinct route from keystone_run where run_id=? order by 1',(RUN,)).fetchall():
  rows=[]
  for inst,s0,k in c.execute('select instance_id,started_ms,id from keystone_run where run_id=? and route=?',(RUN,rt)).fetchall():
    M={g:r for g,r in c.execute('select guid,role from keystone_member where keystone_run=?',(k,))}; h=[g for g in M if 'heal' in M[g]][0]
    for m in M:
        if M[m]=='tank': continue
        T=c.execute('select t,health_removed,max_hp,hp,spell from damage_taken where run_id=? and guid=? and instance_id=? and t between ? and ?',(RUN,m,inst,s0,s0+260000)).fetchall()
        for a,b in cut([t/1000 for t,_,_,_,s in T if s==1238439]):
            tk=[q for q in T if a-1<=q[0]/1000<=b]; mx=max(q[2] or 1 for q in tk); g=[0,0,0]; S=collections.Counter(); first=9.9
            for t,by,sp,ef,ab_ in c.execute('select t,guid,spell,effective,absorbed from heal_done where run_id=? and instance_id=? and target=? and t between ? and ?',(RUN,inst,GU.get(m),a*1000-1000,b*1000)):
                i=0 if by==h else 1 if by==m else 2; am=100*(ef or 0)/mx; g[i]+=am; S[('HSO'[i],sp)]+=am
                if i==0 and first>9: first=t/1000-a
            rows.append((*g,sum(100*(q[1] or 0)/mx for q in tk),min(100*(q[3] or 0)/(q[2] or 1) for q in tk),first,S))
  show('ours '+rt,rows,str)
