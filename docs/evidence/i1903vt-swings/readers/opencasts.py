"""opencasts.py casts-logs.jsonl ARCHIVE...: all casts from 3 s before to 6 s after the first blow on a boss, by specialization: share of the pulls with the cast and its median second, logs of +18 and more beside ours."""
import sys,json,sqlite3,collections,statistics as st,subprocess,re
S={250:'DeathKnight-Blood',65:'Paladin-Holy',71:'Warrior-Arms',262:'Shaman-Elemental',261:'Rogue-Subtlety'}
B={241812:"Hoardmonger",244100:"Sentinel",246404:"Nalorakk"}
import os
lv={p[:-5]:json.load(open('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/'+p))['mythic_level'] for p in os.listdir('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk') if p[:-5].isdigit()}
L=collections.defaultdict(list); pl=collections.defaultdict(set); nm={}
for l in open(sys.argv[1]):
    x=json.loads(l)
    if lv[x['run']]<18 or x['spec'] not in S.values(): continue
    L[x['boss'],x['spec'],x['spell']].append((x['run'],x['t'])); pl[x['boss'],x['spec']].add(x['run']); nm[x['spell']]=x['name']
O=collections.defaultdict(list); po=collections.Counter()
for a in sys.argv[2:]:
    c=sqlite3.connect(f'file:{a}?mode=ro',uri=True); u=dict(c.execute('select id,entry from unit'))
    for kid,s in c.execute('select id,started_ms from keystone_run').fetchall():
        m=dict(c.execute('select guid,spec from keystone_member where keystone_run=?',(kid,))); gs=','.join(map(str,m))
        for b,n in B.items():
            ids=','.join(str(i) for i,e in u.items() if e==b); z=c.execute(f'select min(t) from damage_done where guid in ({gs}) and target in ({ids}) and t>?',(s,)).fetchone()[0]
            if not z: continue
            po[n]+=1
            for t,g,p in c.execute(f"select t,guid,payload from event_row where guid in ({gs}) and feature='rotation' and type='cast_verified' and t between ? and ?",(z-3000,z+6500)):
                O[n,S.get(m[g]),json.loads(p)['spell']].append(((a,kid),(t-z)/1000))
def name(i):
    if i not in nm:
        o=subprocess.run(['/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2','get','SpellName','--id',str(i)],capture_output=True,text=True).stdout; r=re.search(r'^Name\s+(.+)$',o,re.M); nm[i]=r[1].strip() if r else str(i)
    return nm[i]
for b in B.values():
    for s in S.values():
        nl=len(pl[b,s]); no=po[b]; print(f'== {b} {s}: logs {nl} pulls, ours {no}')
        ks={k for (x,y,k) in list(L)+list(O) if x==b and y==s}
        R=[]
        for k in ks:
            a,o=L.get((b,s,k),[]),O.get((b,s,k),[]); R.append((-(len(a)/max(nl,1)+len(o)/max(no,1)),k,a,o))
        f=lambda v,n:f"{len({r for r,_ in v})/max(n,1):4.0%} x{len(v)/max(n,1):.1f} at {st.median(t for _,t in v):+.1f}" if v else '   -'
        for _,k,a,o in sorted(R,key=lambda r:r[0]): print(f"   {name(k)[:28]:28s} {k:8d} logs {f(a,nl):22s} ours {f(o,no)}")
