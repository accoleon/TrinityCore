# deaths.py <archive.sqlite> <run> <ours.pkl>: each death once: key, second, place, cause, damage of the last 3 s, own defensives ready in them and unused, those standing
import sys,sqlite3,pickle,collections as C
from defs import *
d=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True); rn=int(sys.argv[2]); R=pickle.load(open(sys.argv[3],'rb'))
K={r[0]:r[1:] for r in d.execute('select instance_id,id,route,started_ms from keystone_run where run_id=?',(rn,))}
M={r[0]:r[1:] for r in d.execute('select guid,name,spec from keystone_member')} if 'name' in [x[1] for x in d.execute('pragma table_info(keystone_member)')] else {}
U=dict(d.execute('select id,name from unit where run_id=?',(rn,)).fetchall()) if 'run_id' in [x[1] for x in d.execute('pragma table_info(unit)')] else dict(d.execute('select id,name from unit'))
P={}                                    # guid -> (key, member)
for r in R:
    for g,p in r['P'].items(): P[r['key'],g]=p; P.setdefault(g,p)
last={}; n=bad=0; per=C.Counter()
for g,t,i,x,y,src,sp,sc,k in d.execute('select guid,t,instance_id,x,y,source,spell,school,kind from damage_taken where run_id=? and killed=1 order by t',(rn,)).fetchall():
    if i not in K or t-last.get(g,-10**9)<5000: continue
    last[g]=t; n+=1; key,route,st=K[i]; per[key,route]+=1; p=P.get((key,g)) or P.get(g); s=(t-st)/1000
    w=[z for z in p['H'] if s-3<z[0]<=s+.3]; mx=p['maxhp']; tot=sum(z[1] for z in w)/mx*100
    pr=p['press']; ready=[];up=[]
    for q in {b for a,b in pr}:
        e=D[q]; u=[a for a,b in pr if b==q and a<=s+.2]; z=u[-1] if u else -9999
        if s-z<=e[4]: up.append(e[0])
        elif s-3-z>=e[6] and not any(s-3<=a<=s+.2 for a in u):
            off=worth(q,p['H'],s-3,mx)/mx*100
            if off>=2: ready.append(f"{e[0]} ({off:.0f}%)")
    ot=any(s-3<=a<=s+.2 for a,b in pr); bad+=bool(ready)
    nm=d.execute('select name from unit where id=?',(sp and src or src,)).fetchone()
    print(f"key {key} {route} {s:.0f} s ({x:.0f}, {y:.0f}) {p['spec']} | {nm and nm[0]} spell {sp} {k} | {tot:.0f}% of health in 3 s, {len(w)} hits | up: {', '.join(up) or '-'} | ready, unused: {', '.join(ready) or '-'}{' (another pressed)' if ot and ready else ''}")
print('deaths',n,'with a fitting defensive ready and unused in the last 3 s',bad); print(dict(per))
