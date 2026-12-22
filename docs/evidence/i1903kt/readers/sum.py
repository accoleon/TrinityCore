"""sum.py T0 SECS : for each bot of the two loadouts the damage, healing and absorb by spell, pooled over parties, beside the log's."""
import sqlite3,json,sys,collections as C,statistics as st
t0=int(sys.argv[1]); secs=int(sys.argv[2])
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903kt/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
r=sqlite3.connect('file:/home/accoleon/wowmidnight-runtime/tmp-kt/ref.sqlite?mode=ro',uri=True)
g=dict(c.execute("select guid,name from bot")); D=C.defaultdict(list); A=C.defaultdict(list); K=C.Counter()
for q,k,p in c.execute("select guid,feature||'.'||type,payload from event where t between ? and ? and subsystem='Combat'",(t0,t0+secs*1000)):
    d=json.loads(p); n=g.get(q,'?')[:-1]
    if k in('damage.done','heal.done'): D[(n,k[:4],d.get('spell'))].append(d['amount'])
    if k=='damage.taken':
        for x in filter(None,(d.get('absorbs')or '').split(',')): s,a=x.split(':')[:2]; A[int(s)].append(int(a))
    if k.startswith('rotation.cast') and 'verified' in k and 'un' not in k: K[(n,d.get('spell'))]+=1
W={432616,441590,1239282,1239276,447258,447246,447250,1305921,434246,434574,85222,85673,433722,1241866,432607,1239002}
for (n,k,s),v in sorted(D.items(),key=str):
    if s in W:
        L=[x[0] for x in r.execute("select amount from ev where side='source' and ab=? and who in(1,8,20) and type=? and amount>0",(s,'damage' if k=='dama' else 'heal'))]
        print(n,k,s,'n',len(v),'median',round(st.median(v)),'| log n',len(L),'median',round(st.median(L)) if L else '-')
for s,v in A.items():
    L=[x[0] for x in r.execute("select amount from ev where side='source' and ab=? and type='absorbed'",(s,))]
    print('absorb',s,'n',len(v),'sum',sum(v),'median',round(st.median(v)),'| log n',len(L),'median',round(st.median(L)) if L else '-')
for n in('Kedrelsor','Braevlitoth'): print(n,{s:round(x*60/secs/3,1) for (m,s),x in K.most_common(40) if m==n})
