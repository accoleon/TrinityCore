"""our.py DB KEYSTONE T0 T1 [part,...]: one of our keys as lg.py prints a logged one. usage: python3 our.py x.sqlite 2 0 125 targets,damage,casts,taken,swings"""
import sqlite3,sys,json,collections as C,os
db,k,T0,T1=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]); what=(sys.argv[5] if len(sys.argv)>5 else 'targets,damage,casts,taken,swings').split(',')
d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
inst,st,lv,run,route=d.execute('select instance_id,started_ms,level,run_id,route from keystone_run where id=?',(k,)).fetchone()
SP={104:'Guard',250:'Blood',268:'Brewm',62:'Arcan',65:'Holy',257:'HolyP',266:'Demon',261:'Subtl',71:'Arms',263:'Enhan',262:'Eleme'}
sp={g:SP.get(s,s) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
un={r[0]:(r[1],r[2]) for r in d.execute('select id,entry,name from unit')}; low={r[1]:r[0] for r in d.execute('select id,low from unit')}
import re
NM={}
p=os.path.dirname(os.path.abspath(__file__))+'/names.json'
if os.path.exists(p): NM={int(a):b for a,b in json.load(open(p)).items()}
nm=lambda s:NM.get(s,s)
a,b=st+T0*1000,st+T1*1000; sec=lambda t:(t-st)/1000
print(db,'key',k,'level',lv,route,'started',st)
al=C.defaultdict(list)
cs=C.defaultdict(dict); mx={}
for t,u,hp,m in d.execute('select t,unit,hp,max_hp from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,a,b)):
    if m: cs[u][int(sec(t))]=100*hp/m; mx[u]=m
cc=C.defaultdict(list)
for u,x,y,z in d.execute('select unit,begin_ms,end_ms,end_hp from creature_combat where run_id=? and instance_id=? and begin_ms<?',(run,inst,b)): cc[u].append((sec(x),sec(y) if y else 9e9,z))
dd=d.execute('select t,guid,target,amount,spell,source from damage_done where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,a,b)).fetchall()
first={};last={};dm=C.Counter()
for t,g,u,am,s,so in dd: first.setdefault(u,sec(t)); last[u]=sec(t); dm[u]+=am or 0
if 'targets' in what:
    print('target | max health M | fight begin | first hit | last hit | damage M | health by 5 s')
    for u in sorted(cc,key=lambda u:cc[u][0][0]):
        if u not in first: continue
        h=cs[u]; v=100; line=[]
        for t in range(int(T0),int(T1)+1):
            v=h.get(t,v)
            if t%5==0: line.append('-' if t<cc[u][0][0] else '.' if t>cc[u][-1][1] else '%.0f'%v)
        print(f"{un[u][1][:22]:22} {mx.get(u,0)/1e6:6.1f} {cc[u][0][0]:6.1f} {first[u]:6.1f} {last[u]:6.1f} {dm[u]/1e6:6.1f} | {' '.join(line)}")
if 'damage' in what:
    B=C.defaultdict(C.Counter);N=C.defaultdict(set)
    for t,g,u,am,s,so in dd: x=int(sec(t)//5*5); B[x][sp.get(g,'?')]+=am or 0; B[x]['all']+=am or 0; N[x].add(u)
    print('5 s | M/s all | per player | struck | alive')
    for x in sorted(B): print(x,'%.2f'%(B[x]['all']/5e6),{q:round(v/5e6,2) for q,v in B[x].most_common() if q!='all'},len(N[x]),sum(any(p<=x+5<q for p,q,_ in cc[u]) for u in cc))
if 'casts' in what:
    for g in sp:
        print('##',sp[g]); out=[]; lastc={}
        for t,f,p in d.execute("select t,feature,payload from event_row where run_id=? and guid=? and t between ? and ? and type='cast_verified' order by t",(run,g,a,b)):
            j=json.loads(p); s=j.get('spell'); 
            if s in lastc and t-lastc[s]<300: continue
            lastc[s]=t; tg=j.get('target') or j.get('member') or ''; out.append(f"{sec(t):.1f} {nm(s)}")
        print('; '.join(out))
if 'taken' in what or 'swings' in what:
    B=C.defaultdict(C.Counter);S=C.defaultdict(C.Counter);lo={};W=C.defaultdict(C.Counter)
    for t,g,so,s,hr,ab,stg,hp,m,kl,kd in d.execute('select t,guid,source,spell,health_removed,absorbed,staggered,hp,max_hp,killed,kind from damage_taken where run_id=? and instance_id=? and t between ? and ? order by t',(run,inst,a,b)):
        if g not in sp: continue
        x=int(sec(t)//5*5); v=(hr or 0)+(ab or 0); B[x][sp[g]]+=v; S[sp[g]][(un.get(so,('',''))[1] if not s else nm(s))]+=v
        if not s: W[x][sp[g]]+=1
        if m: lo[x,sp[g]]=min(lo.get((x,sp[g]),100),100*hp/m)
        if kl: print('   DEATH',round(sec(t),1),sp[g],un.get(so),nm(s))
    print('taken per 5 s, k (lowest health %)')
    for x in sorted(B): print(x,{q:f"{v/1e3:.0f}({lo.get((x,q),100):.0f})" for q,v in B[x].most_common()})
    for q in S: print(q,{x:round(v/1e3) for x,v in S[q].most_common(9)})
    print('swings per 5 s',{x:dict(v) for x,v in sorted(W.items())})
