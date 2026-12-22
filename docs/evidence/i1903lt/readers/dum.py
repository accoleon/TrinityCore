"""dum.py EVENTS START_MS SECONDS [GUID=NAME ...] (names for guids given to later bots): the lone copies on one (a) and eight (h) dummies: per ability share, hits a minute, targets a volley, critical share, median non-critical hit (a heal with its overheal)."""
import sqlite3,json,sys,collections as C,statistics as st
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); a=int(sys.argv[2]); S=int(sys.argv[3]); n=dict(c.execute('select guid,name from bot')); n.update({int(x.split('=')[0]):x.split('=')[1] for x in sys.argv[4:]}); N=sqlite3.connect('/tmp/lt-dbc.sqlite')
nm=lambda i:(N.execute('select Name from SpellName where ID=?',(i,)).fetchone() or ['Melee'])[0]
D=C.defaultdict(list); K=C.defaultdict(C.Counter)
for t,g,f,p in c.execute("select t,guid,feature||type,payload from event where t between ? and ? and (feature='damage' and type='done' or feature='heal' and type='done' or feature='rotation' and type like 'cast_%verified')",(a,a+S*1000)):
    b=n.get(g,'')
    if b[:-2] not in('Kedrel','Braev'): continue
    d=json.loads(p); k=(b[:-2],b[-2])
    if f.startswith('rotation'): K[k][d['spell']]+=1
    else: D[(k,f[:4])].append((d.get('spell') or 0,bool(d.get('source_entry')),t,b,d.get('amount',0),bool(d.get('crit')),d.get('overheal',0) or 0))
for k,E in sorted(D.items()):
    tot=sum(e[4] for e in E); R=C.defaultdict(list); print('##',*k[0],k[1],f'{tot/2/S/1e3:.0f}k a second')
    for e in E: R[(e[0],e[1])].append(e)
    for (s,pet),L in sorted(R.items(),key=lambda x:-sum(e[4] for e in x[1]))[:22]:
        V=[]
        for e in sorted(L,key=lambda e:(e[3],e[2])):
            if V and V[-1][0]==e[3] and e[2]-V[-1][1]<60: V[-1][2]+=1
            else: V.append([e[3],e[2],1])
        x=[e[4] for e in L if not e[5]]; print(f"  {s:8} {nm(s)[:26]:26} {'pet' if pet else '   '} {sum(e[4] for e in L)/2/S/1e3:7.1f}k {100*sum(e[4] for e in L)/tot:5.1f}% n/m {len(L)*30/S:6.1f} volleys/m {len(V)*30/S:5.1f} x{len(L)/len(V):4.1f} crit {sum(e[5] for e in L)/len(L):.2f} noncrit {st.median(x) if x else 0:9.0f} casts/m {K[k[0]].get(s,0)*30/S:.1f}")
