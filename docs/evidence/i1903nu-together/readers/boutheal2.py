"""Healing while a member bleeds of Razor Dive (bouts of 8 ticks or more, or ended by its death), % of its maximum health, shields counted where they absorb.
argv: db run [out]. Columns: healer / self / others / all, taken (health + absorbed), lowest health, second of the healer's first heal; what the healer did in the bout:
casts on the victim, on others, that heal nobody (damage, movement, buffs), seconds out of 40 yd. Bouts of the healer itself apart."""
import sys,collections,sqlite3,statistics as st,math,json
src=open(__file__.rsplit('/',1)[0]+'/logs.py').read().split('def log(r)')[0]; exec(src)
DB,RUN=sys.argv[1],int(sys.argv[2])
HSH={1307578,432607,17,1246768,1253593,1262763,86273,114908,431381,271466,1246769}   # shields the healer gives
def cut(v):
    v.sort(); cur=[]; out=[]
    for q in v+[1e9]:
        if cur and q-cur[-1]>2.5:
            if len(cur)>=8: out.append((cur[0],cur[-1]))
            cur=[]
        cur.append(q)
    return out
ROW=collections.OrderedDict()
def show(tag,rows,names):
    for who,sel in (('others',[r for r in rows if not r['me']]),('healer itself',[r for r in rows if r['me']])):
        if not sel: continue
        m=lambda k:st.mean([r[k] for r in sel]); S=collections.Counter(); D=collections.Counter()
        for r in sel: S.update(r['S']); D.update(r['D'])
        n=len(sel); al=m('h')+m('s')+m('o')
        print(f"{tag:18s} {who:13s} n {n:2d} | healer {m('h'):4.0f} self {m('s'):4.0f} others {m('o'):4.0f} all {al:4.0f} | taken {m('t'):4.0f} | lowest {st.median([r['low'] for r in sel]):3.0f} | first heal {st.median([r['first'] for r in sel]):4.1f} s | casts victim {m('cv'):4.1f} others {m('co'):4.1f} none {m('cn'):4.1f} | away {m('far'):4.1f} s | died {sum(r['dead'] for r in sel)}")
        print('      heals:',' '.join(f"{k[0]}:{names(k[1])}:{v/n:.0f}" for k,v in S.most_common(12)))
        print('      casts that heal nobody:',' '.join(f"{names(k)}:{v/n:.1f}" for k,v in D.most_common(8)))
def finish(r,ab,sp_o,mx):
    for sp,am in sp_o: 
        i='h' if sp in HSH else 's'; r[i]+=am; r['S'][(i.upper()+'*',sp)]+=am
for r in ('24953478','23351536','24460440','23320902','27677950'):
    x=ref(r); tank=x.by_role('tank')[0]; h=(x.by_role('healer') or x.by_role('heal'))[0]; f=lambda e:x.fs(e['timestamp']); act,ab=x.master()[:2]
    owner={a:(act[a].get('petOwner') or a) for a in act}; ev=collections.defaultdict(list); mx={}
    T=x.events('DamageTaken','Friendlies',0,260,check=False); H=x.events('Healing','Friendlies',0,260,check=False); C=[e for e in x.events('Casts','Friendlies',0,260,check=False) if e.get('sourceID')==h and e['type']=='cast' and e['abilityGameID']!=1]
    healids={e['abilityGameID'] for e in H if owner.get(e.get('sourceID'))==h}
    tr={m:sorted(cor.tracks(x).get(m,[])) for m in owner if m in cor.tracks(x)}
    def at(m,t):
        p=[q for q in tr.get(m,[]) if abs(q[0]-t)<2]; return min(p,key=lambda q:abs(q[0]-t))[1:3] if p else None
    for e in T:
        if e.get('maxHitPoints',0)>5e5: mx[e['targetID']]=e['maxHitPoints']
        if e.get('abilityGameID')==1238439 and e['targetID']!=tank: ev[e['targetID']].append(f(e))
    rows=[]
    for m,v in ev.items():
        for a,b in cut(v):
            q=dict(h=0,s=0,o=0,S=collections.Counter(),D=collections.Counter(),first=9.9,me=m==h,dead=0,cv=0,co=0,cn=0,far=0)
            for e in H:
                if e['targetID']!=m or not a-1<=f(e)<=b: continue
                o=owner.get(e.get('sourceID'),e.get('sourceID')); i='h' if o==h else 's' if o==m else 'o'; am=100*e.get('amount',0)/mx[m]; q[i]+=am; q['S'][(i.upper(),e['abilityGameID'])]+=am
                if i=='h' and q['first']>9: q['first']=f(e)-a
            tk=[e for e in T if e['targetID']==m and a-1<=f(e)<=b]
            q['t']=sum(100*(e.get('amount',0)+e.get('absorbed',0))/mx[m] for e in tk); q['low']=min([100*e['hitPoints']/e['maxHitPoints'] for e in tk if e.get('maxHitPoints',0)>5e5] or [100])
            for e in C:
                if a<=f(e)<=b:
                    if e['abilityGameID'] not in healids: q['cn']+=1; q['D'][e['abilityGameID']]+=1
                    elif e.get('targetID')==m: q['cv']+=1
                    else: q['co']+=1
            for s in range(int(b-a)+1):
                P,Q=at(h,a+s),at(m,a+s)
                if P and Q and math.dist(P,Q)>40: q['far']+=1
            rows.append(q)
    show('log '+r,rows,lambda s:str(ab.get(s,'?')).replace(' ','')+str(s))
c=sqlite3.connect('file:%s?mode=ro'%DB,uri=True); GU={l:i for i,l in c.execute('select id,low from unit where entry=0')}
healids={s for s, in c.execute('select distinct spell from heal_done')}
for rt, in c.execute('select distinct route from keystone_run where run_id=? order by 1',(RUN,)).fetchall():
  rows=[]
  for inst,s0,k in c.execute('select instance_id,started_ms,id from keystone_run where run_id=? and route=?',(RUN,rt)).fetchall():
    M={g:(r,n) for g,r,n in c.execute('select guid,role,name from keystone_member where keystone_run=?',(k,))}; h=[g for g in M if 'heal' in M[g][0]][0]
    cs=[(t,json.loads(p)) for t,p in c.execute("select t,payload from event_row where run_id=? and guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ?",(RUN,h,s0,s0+260000))]
    for m in M:
        if M[m][0]=='tank': continue
        T=c.execute('select t,health_removed,max_hp,hp,spell,absorbed,absorbs,killed from damage_taken where run_id=? and guid=? and instance_id=? and t between ? and ?',(RUN,m,inst,s0,s0+260000)).fetchall()
        for a,b in cut([t/1000 for t,*z in T if z[3]==1238439]):
            tk=[q for q in T if a-1<=q[0]/1000<=b+.05]; mx=max(q[2] or 1 for q in tk)
            q=dict(h=0,s=0,o=0,S=collections.Counter(),D=collections.Counter(),first=9.9,me=m==h,dead=int(any(z[7] for z in tk)),cv=0,co=0,cn=0,far=0)
            for t,by,sp,ef,src in c.execute('select t,guid,spell,effective,source from heal_done where run_id=? and instance_id=? and target=? and t between ? and ?',(RUN,inst,GU.get(m),a*1000-1000,b*1000)):
                i='h' if by==h else 's' if by==m else 'o'; am=100*(ef or 0)/mx; q[i]+=am; q['S'][(i.upper(),sp)]+=am
                if i=='h' and q['first']>9: q['first']=t/1000-a
            sh=collections.Counter()
            for z in tk:
                for w in (z[6] or '').split(','):
                    if ':' in w: s,v=w.split(':'); sh[int(s)]+=100*int(v)/mx
            finish(q,None,sh.items(),mx)
            q['t']=sum(100*((z[1] or 0)+(z[5] or 0))/mx for z in tk); q['low']=min(100*(z[3] or 0)/(z[2] or 1) for z in tk)
            for t,p in cs:
                if a*1000<=t<=b*1000:
                    if p['spell'] not in healids and p['spell'] not in (17,33076,2050): q['cn']+=1; q['D'][p['spell']]+=1
                    elif p.get('target')==M[m][1]: q['cv']+=1
                    else: q['co']+=1
            pos={}
            for t,g,X,Y in c.execute('select t,guid,x/100.0,y/100.0 from member_sample where run_id=? and guid in (?,?) and t between ? and ?',(RUN,m,h,a*1000,b*1000)): pos.setdefault(t//1000,{})[g]=(X,Y)
            q['far']=sum(1 for p in pos.values() if len(p)==2 and math.dist(p[m],p[h])>40)
            rows.append(q)
  show('ours '+rt,rows,str)
