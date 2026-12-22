"""walk.py: the logged Guardian's combat starts (12 s without damage before): seconds from the first Moonfire to Thrash, Barkskin,
Incarnation and Lunar Beam, Moonfires and Thrashes in the first 10 s, and Growl."""
import sqlite3,json,statistics as st
r=sqlite3.connect('/home/accoleon/wowmidnight-runtime/tmp-lv/ref.sqlite')
C=[(t,a) for t,a in r.execute("select t,ab from ev where side='source:Casts' and type='cast' order by t")]
D=[t for t, in r.execute("select t from ev where side='source:DamageDone' order by t")]
S=[D[0]]+[b for a,b in zip(D,D[1:]) if b-a>6000]
n={8921:'Moonfire',77758:'Thrash',22812:'Barkskin',102558:'Incarnation',204066:'LunarBeam',192081:'Ironfur'}
rows=[]
for i,s in enumerate(S):
    e=min(s+40000,S[i+1] if i+1<len(S) else 1e12); w=[(t-s,a) for t,a in C if s-1500<=t<e]
    f={v:next((round(t/1000,1) for t,a in w if a==k),None) for k,v in n.items()}
    c=lambda k:sum(1 for t,a in w if a==k and t<10000)
    rows.append(f); print(i+1,round(s/1000),f,'in 10 s: Moonfire',c(8921),'Thrash',c(77758),'Ironfur',c(192081))
for v in n.values():
    x=[q[v] for q in rows if q[v] is not None]; print(v,len(x),'of',len(rows),'median',st.median(x) if x else '-')
