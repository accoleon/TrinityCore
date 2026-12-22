"""group.py EVENTS START SECONDS: the staged groups of three: the Paladin's casts a minute (Holy Shock at enemy or member), beacon share per source heal, Corrupted Blood crits, Blood's lowest health."""
import sqlite3,json,sys,collections as C,statistics as st
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot')); a=int(sys.argv[2]); S=int(sys.argv[3]); b=a+S*1000
N=sqlite3.connect('/tmp/lt-dbc.sqlite'); nm=lambda i:(N.execute('select Name from SpellName where ID=?',(i,)).fetchone() or ['?'])[0]
K=C.defaultdict(C.Counter);H=C.defaultdict(list);HP=C.defaultdict(list)
for g,t,f,ty,p in c.execute("select guid,t,feature,type,payload from event where t between ? and ? and (feature='rotation' and type like 'cast_%verified' or feature='heal' and type='done')",(a,b)):
    x=n.get(g,'')
    if not x.startswith(('Braevz','Braevw')) : continue
    d=json.loads(p)
    if f=='rotation': K[x][nm(d['spell'])+((' enemy' if d.get('target_entry') else ' member') if d['spell']==20473 else '')]+=1
    else:
        H[x].append((t,d['spell'],d['amount'],d.get('target'))); HP[x].append(d.get('target_hp_pct') or 100)
T=C.Counter()
for x,k in sorted(K.items()):
    T.update(k); print(x,'casts/min',{s:round(v*60/S,1) for s,v in k.most_common(12)},'healed targets at %',[round(q) for q in st.quantiles(HP[x],n=4)] if len(HP[x])>4 else '')
print('mean casts/min',{s:round(v*60/S/max(1,len(K)),1) for s,v in T.most_common(14)})
R=C.defaultdict(list); U=C.Counter()
for x,L in H.items():
    L.sort()
    for i,(t,s,am,tg) in enumerate(L):
        if s==53652 or am<2000: continue
        near=[y for y in L[max(0,i-8):i+9] if abs(y[0]-t)<30 and y[1]!=53652 and y is not L[i]]
        if near: continue
        tr=[y for y in L[max(0,i-8):i+9] if abs(y[0]-t)<30 and y[1]==53652]; U[s]+=1
        for y in tr: R[s].append(round(y[2]/am,3))
for s,k in U.most_common(): print('copies of',s,nm(s),'lone heals',k,C.Counter(R[s]).most_common(4))
