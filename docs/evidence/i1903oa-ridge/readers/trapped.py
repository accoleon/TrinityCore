# everything a member casts in the 9 s after a Glacial Tomb wave, by NAME, logs and ours, casts for every 10 member-waves; ours from every event type that carries a spell
import pickle,sqlite3,json,collections as C
E='/home/accoleon/wowmidnight-runtime/evidence/'
K=pickle.load(open(E+'i1903nt-ridge/work/casts.pkl','rb')); A=pickle.load(open(E+'i1903np-ridge/work/avatar.pkl','rb')); nm={}
for k in K.values(): nm.update(k['ab'])
SP={65:'Paladin-Holy',268:'Monk-Brewmaster',104:'Druid-Guardian',71:'Warrior-Arms',62:'Mage-Arcane',261:'Rogue-Subtlety',266:'Warlock-Demonology',263:'Shaman-Enhancement',257:'Priest-Holy',264:'Shaman-Restoration',250:'DeathKnight-Blood',262:'Shaman-Elemental'}
L=C.defaultdict(C.Counter); LN=C.Counter(); LT=C.defaultdict(list)
for run,k in K.items():
    W=[t for ev in A[run].values() for t,ty,s in ev if s==1241463 and ty=='cast']
    for g,(s,_) in k['pl'].items(): LN[s]+=len(W)
    for c in k['casts']:
        if c[3]=='cast' and c[2]!=1 and c[1] in k['pl']:
            for w in W:
                if 0<=c[0]-w<9: L[k['pl'][c[1]][0]][nm.get(c[2],c[2])]+=1; LT[k['pl'][c[1]][0],nm.get(c[2],c[2])].append(round(c[0]-w,1)); break
O=C.defaultdict(C.Counter); ON=C.Counter(); OT=C.defaultdict(list)
d=sqlite3.connect('file:../nv.sqlite?mode=ro',uri=True); run=d.execute('select max(run_id) from keystone_run').fetchone()[0]
for ki,inst in d.execute('select id,instance_id from keystone_run where run_id=?',(run,)).fetchall():
    W=[]
    for t, in d.execute('select c.begin_ms from creature_combat c join unit u on u.id=c.unit where run_id=? and instance_id=? and entry=246591 order by 1',(run,inst)):
        if not W or t-W[-1]>6000: W.append(t)
    m={g:SP.get(s,s) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(ki,))}
    for s in m.values(): ON[s]+=len(W)
    seen={}
    for t,g,f,ty,p in d.execute("select t,guid,feature,type,payload from event_row where run_id=? and instance_id=? and (type in('cast_verified','cast_unverified','move_ability') or (feature='cooldown' and type='cast')) order by t",(run,inst)):
        j=json.loads(p); s=j.get('spell')
        if not s or j.get('result','ok')!='ok' or g not in m: continue
        n=nm.get(s) or j.get('name') or s
        if t-seen.get((g,n),-9999)<900: continue
        seen[g,n]=t
        for w in W:
            if -300<=t-w<9000: O[m[g]][n]+=1; OT[m[g],n].append(round((t-w)/1000,1)); break
import statistics as S
for s in sorted(L):
    if not ON[s]: continue
    r=[]
    for n,x in L[s].items():
        a=10*x/LN[s]; b=10*O[s].get(n,0)/ON[s]
        if a>=1 and b<a*.6: r.append((a-b,f"{n} {a:.1f}/{b:.1f}"+(f" (at {S.median(LT[s,n]):.1f}s/{S.median(OT[s,n]):.1f}s)" if OT.get((s,n)) else f" (at {S.median(LT[s,n]):.1f}s/never)")))
    print(f"\n{s}: log {LN[s]} member-waves, ours {ON[s]}. Cast less by ours, log/ours in 10 waves:",'; '.join(x for _,x in sorted(r,reverse=True)[:16]))
    for n in('Bladestorm','Cloak of Shadows','Vanish','Divine Shield','Blessing of Freedom',"Tiger's Lust",'Spirit Walk'):
        if L[s].get(n) or O[s].get(n): print('     ',n,'log',L[s].get(n,0),sorted(LT[s,n]),'| ours',O[s].get(n,0),sorted(OT[s,n])[:20])
