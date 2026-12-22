"""like.py LABEL: damage per non-critical hit (twice as much for a critical one, as the log shows both) outside Incarnation and Lunar
Beam, the staged Guardians against the log. The log's hits are divided by 1.03 for the group's Chaos Brand on magic; Mangle and the swing are the log's amounts before armour (the dummies have next to none)."""
import sqlite3,json,sys,collections as C,statistics as st
W='/home/accoleon/wowmidnight-runtime/tmp-lv/'
m={a.split()[0]:int(a.split()[1]) for a in open(W+'win-%s.txt'%sys.argv[1])}
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903lv/logs/worldserver/bots-events.sqlite?mode=ro',uri=True); r=sqlite3.connect(W+'ref.sqlite')
g=[q for q,n in c.execute("select guid,name from bot") if n.startswith('Brelgeif')]
N={77758:'Thrash',192090:'Thrash bleed',164812:'Moonfire',33917:'Mangle',1301157:'Rampant Thorn',414613:'Lunar Beam*',1270292:'Lunar Beam target*',1308093:"Spirit's Wrath",1270065:'Vicious Brambles',197626:'Starsurge',0:'swing'}
O=C.defaultdict(list); a,b=m['dummies'],m['group-end']
for q in g:
    casts=[(t,json.loads(p).get('spell')) for t,p in c.execute("select t,payload from event where guid=? and t between ? and ? and type='cast_verified'",(q,a-40000,b))]
    I=[(t,t+45000) for t,s in casts if s==102558]; B=[(t,t+13000) for t,s in casts if s==204066]
    for t,p in c.execute("select t,payload from event where guid=? and t between ? and ? and subsystem='Combat' and type='done' and feature='damage'",(q,a,b)):
        d=json.loads(p); s=d.get('spell') or 0; per='tick' if d.get('kind')=='periodic' else 'hit'
        beam=any(x<=t<=y for x,y in B); inc=any(x<=t<=y for x,y in I)
        if inc or (beam and s not in(414613,1270292)): continue
        if not d['crit']: O[s,per].append(d['amount'])
iv=C.defaultdict(list); on={}
for t,ty,ab in r.execute("select t,type,ab from ev where side='target:Buffs' and ab in(102558,204066) order by rowid"):
    if ty=='applybuff': on[ab]=t
    elif ty=='removebuff': iv[ab].append((on.pop(ab,0),t))
f=lambda ab,t:any(x<=t<=y for x,y in iv[ab])
L=C.defaultdict(list)
for t,ab,js in r.execute("select t,ab,js from ev where side='source:DamageDone'"):
    s=0 if ab==1 else ab
    if s not in N or f(102558,t) or (f(204066,t) and s not in(414613,1270292)): continue
    j=json.loads(js)
    if j['hitType']==1: L[s,'tick' if j.get('tick') else 'hit'].append((j['unmitigatedAmount']) if s in(33917,0) else (j['amount']+j.get('absorbed',0))/1.03)
print('%-20s %-5s %5s %8s %8s | %5s %8s %8s | median mean'%('ability','','ours n','median','mean','log n','median','mean'))
for k in sorted(L,key=str):
    if O.get(k): x,y=st.median(O[k]),st.median(L[k]); X,Y=st.mean(O[k]),st.mean(L[k]); print('%-20s %-5s %5d %8.0f %8.0f | %5d %8.0f %8.0f | %.2f   %.2f'%(N[k[0]],k[1],len(O[k]),x,X,len(L[k]),y,Y,x/y,X/Y))
