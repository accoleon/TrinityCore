"""Every spell of a member beyond 40 yd from its living healer in combat, over the newest run of each archive, with the order that put or held the
two apart. usage: spells.py DB..."""
import sqlite3,json,math,sys,collections as C,statistics as S
HE=(257,256,264,65,105,270,1468); TK=(250,268,104,73,66,581); FAR=40
tot=C.Counter(); rows=[]; base=C.Counter()
for p in sys.argv[1:]:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]; nm=p.split('/')[-1][:-7]
    for k,i,st,rt in d.execute('select id,instance_id,started_ms,route from keystone_run where run_id=?',(rn,)).fetchall():
        M={g:s for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
        h=next((g for g in M if M[g] in HE),None); tk=next((g for g in M if M[g] in TK),None)
        if not h: continue
        Q=C.defaultdict(dict)
        for t,g,x,y,hp,mx,fl in d.execute('select t,guid,x,y,hp,max_hp,flags from member_sample where run_id=? and instance_id=? and t>=?',(rn,i,st)):
            if g in M: Q[(t-st)//1000][g]=(x/100,y/100,100*hp/max(1,mx),fl)
        dead={}; 
        for t,g in d.execute('select t,guid from damage_taken where run_id=? and instance_id=? and killed>0 and t>?',(rn,i,st)): dead.setdefault(g,[]).append((t-st)//1000)
        EV=C.defaultdict(list)
        q=','.join(map(str,M))
        for t,g,sub,fe,ty,pl in d.execute(f"select t,guid,subsystem,feature,type,payload from event_row where run_id=? and instance_id=? and t>=? and guid in({q}) and ((feature='shelter' and type='target') or (feature='owner' and type='claim') or type in('run_slowed','patrol_pass','resume','call','ride') or (feature='avoid' and type='hazard')) order by t",(rn,i,st)):
            EV[g].append(((t-st)/1000,fe,ty,json.loads(pl)))
        rez=C.defaultdict(lambda:-1)
        def why(g,s):
            """the newest order of member g before second s that explains its place"""
            L=[e for e in EV[g] if s-25<=e[0]<=s+1]
            for t,fe,ty,j in reversed(L):
                if fe=='shelter' and 'via' in j: return 'shelter '+j['via']+('' if j.get('in_time') or j['result']=='wait' else ' late')+(' wait' if j['result']=='wait' else ''),j.get('index')
                if ty=='run_slowed' and j['what']=='begin': return 'slowed',None
                if ty=='patrol_pass': return 'patrol hold',None
                if ty=='claim' and j['owner'] in('way','run','ride','kick','soak'): return j['owner'],None
                if ty=='hazard' and j['what'] in('ground','carried','strike'): return 'hazard',None
            return 'none',None
        secs=sorted(Q); open_={}
        for s in secs+[10**9]:
            for g in M:
                if g==h: continue
                q=Q.get(s,{}); a,b=q.get(g),q.get(h)
                ok=a and b and a[2]>0 and b[2]>0 and a[3]&4
                far=ok and FAR<math.dist(a[:2],b[:2])<200
                if ok: base[nm]+=1; base[nm,'far']+=bool(far); base['tank' if g==tk else 'dealer']+=1; base['tank far' if g==tk else 'dealer far']+=bool(far)
                if far:
                    o=open_.setdefault(g,[s,s,a[2],a[2],0]); o[1]=s; o[3]=min(o[3],a[2]); o[4]+=1
                elif g in open_ and s-open_[g][1]>1:
                    o=open_.pop(g); T=Q[o[0]].get(tk); 
                    dm=math.dist(Q[o[0]][g][:2],T[:2]) if T else 0; dh=math.dist(Q[o[0]][h][:2],T[:2]) if T else 0
                    mover=g if g!=tk and dm>dh else h
                    w,ix=why(mover,o[0]); died=any(o[0]<=x<=o[1]+2 for x in dead.get(g,[]))
                    # health lost
                    rows.append((nm,k,rt[-8:],o[0],o[4],M[g],'member' if mover==g else 'healer',w,o[2],o[3],died))
def group(f):
    G=C.defaultdict(list)
    for r in rows: G[f(r)].append(r)
    return sorted(G.items(),key=lambda x:-sum(r[4] for r in x[1]))
print('member samples in combat',{k:v for k,v in base.items()})
for n in [p.split('/')[-1][:-7] for p in sys.argv[1:]]: print(n,'beyond %d yd: %.2f%%'%(FAR,100*base[n,'far']/max(1,base[n])))
print('%-38s spells seconds  median s  under 60%%  deaths'%'who moved away from the tank, its order')
for k,L in group(lambda r:(r[6],r[7])): print('%-38s %5d %6d %6d %9d %7d'%(' '.join(k),len(L),sum(r[4] for r in L),S.median(r[4] for r in L),sum(r[9]<60 for r in L),sum(r[10] for r in L)))
print('deaths'); 
for r in rows:
    if r[10]: print('  ',*r[:10])
