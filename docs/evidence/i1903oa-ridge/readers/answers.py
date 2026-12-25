# ranked: spells that logged members cast in the 6 s after an enemy ability lands (at least 2.5x their usual rate) and ours do not, per member of the spec and 10 windows. Same reduction both sides.
import pickle,bisect,sqlite3,json,collections as C,os
E='/home/accoleon/wowmidnight-runtime/evidence/'
K=pickle.load(open(E+'i1903nt-ridge/work/casts.pkl','rb')); refs={r['run']:r for r in pickle.load(open(E+'i1903nm-spirit/work/refs.pkl','rb'))}; nm={}
for k in K.values(): nm.update(k['ab'])
for r in refs.values(): nm.update(r['ab'])
SP={65:'Paladin-Holy',268:'Monk-Brewmaster',104:'Druid-Guardian',71:'Warrior-Arms',62:'Mage-Arcane',261:'Rogue-Subtlety',266:'Warlock-Demonology',263:'Shaman-Enhancement',257:'Priest-Holy',264:'Shaman-Restoration',250:'DeathKnight-Blood',262:'Shaman-Elemental'}
def win(ts):
    w=[]
    for t in sorted(ts):
        if not w or t>w[-1]+6: w.append(t)
    return w
A=C.defaultdict(C.Counter); N=C.Counter(); B=C.defaultdict(C.Counter); BT=C.Counter()
for run,k in K.items():
    H=C.defaultdict(list)
    for v in refs[run]['U'].values():
        for h in v.get('hit') or []:
            if h[4] not in(0,1,3): H[h[4]].append(h[0])
    cs=C.defaultdict(list); end=max(c[0] for c in k['casts'])
    for c in k['casts']:
        if c[3]=='cast' and c[2]!=1 and c[1] in k['pl'] and c[0]>=0: cs[k['pl'][c[1]][0]].append((c[0],nm.get(c[2],c[2])))
    for s,v in cs.items():
        BT[s]+=end
        for t,n in v: B[s][n]+=1
    for ab,ts in H.items():
        w=win(ts)
        for s,v in cs.items():
            N[nm.get(ab,ab),s]+=len(w)
            for t,n in v:
                i=bisect.bisect(w,t)-1
                if i>=0 and t-w[i]<=6: A[nm.get(ab,ab),s][n]+=1
O=C.defaultdict(C.Counter); ON=C.Counter()
for db in('nx','nw','nv'):
    d=sqlite3.connect(f'file:../{db}.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for ki,inst in d.execute("select id,instance_id from keystone_run where run_id=?",(run,)).fetchall():
        m={g:SP[s] for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,)) if s in SP}; H=C.defaultdict(list)
        for t,s in d.execute("select distinct t/500,spell from damage_taken where run_id=? and instance_id=? and spell>3",(run,inst)): H[nm.get(s,s)].append(t/2)
        H={a:win(ts) for a,ts in H.items()}
        for a,w in H.items():
            for s in m.values(): ON[a,s]+=len(w)
        seen={}
        for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and (type in('cast_verified','cast_unverified','move_ability') or (feature='cooldown' and type='cast')) order by t",(run,inst)):
            j=json.loads(p); s=j.get('spell')
            if not s or g not in m or j.get('result','ok')!='ok': continue
            n=nm.get(s) or j.get('name') or s
            if t-seen.get((g,n),-9999)<900: continue
            seen[g,n]=t; t/=1000
            for a,w in H.items():
                i=bisect.bisect(w,t)-1
                if i>=0 and t-w[i]<=6: O[a,m[g]][n]+=1
R=[]
for (a,s),c in A.items():
    if ON[a,s]<15 or N[a,s]<3: continue
    for n,x in c.items():
        lift=x/N[a,s]/6/(B[s][n]/BT[s]); lr=10*x/N[a,s]; o=10*O[a,s].get(n,0)/ON[a,s]
        if x>=3 and lift>=2.5 and o<lr*.5: R.append((lr-o,a,s,n,x,N[a,s],lr,o,lift))
seen=C.Counter()
for r in sorted(R,reverse=True):
    seen[r[3],r[2]]+=1
    if seen[r[3],r[2]]>2: continue
    print(f"{r[1]:22s} {r[2]:19s} {r[3]:28s} log {r[4]}x in {r[5]} windows = {r[6]:.1f}/10, ours {r[7]:.1f}/10, {r[8]:.0f}x usual")
