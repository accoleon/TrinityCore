import sys,collections,pickle,statistics as st
from pathlib import Path; sys.path[:0]=[str(Path(__file__).resolve().parent.parent/'i1903eu'),str(Path(__file__).resolve().parent)]
import pack_lib as L, ours_need as O
from projlib import ROWS,HP
for sel in ("26582959","27596246","27681167","27700909","22980036"):
    s=L.ref(sel); al=L.alive_at(s); b=collections.Counter()
    for rows in s.dmg.values():
        for x in rows: b[int(x[0]//10)]+=x[2]
    t0=int(min(v[0] for v in s.life.values()))//10
    print(L.REFS[sel],'damage M/s per 10 s',' '.join(f"{k*10}:{b[k]/1e7:.1f}/{al.get(k*10+5,0)}" for k in range(t0,24)))
# our draw: loss reach and damage in the draw against after it, gathers of 5+
R=collections.defaultdict(lambda:[0]*6)
for k in O.SETS:
    for f in pickle.load(open(f"/tmp/fi/g_{k}.pkl","rb")):
        d=f['o'].get('draw_s',-1)
        if d<4 or not f['life']: continue
        n=int(f["o"]["fight_s"])+1; S=O.series(f["taken"],f["heals"],f["role"],n); a=O.alive(f["life"],n); m=max(a); end=min([x[1] for x in f['deaths']] or [n])
        ent=[(z[0],z[1],z[2],z[3]) for z in f['life'].values() if z[2] in HP]
        for s in range(int(min(n,end))):
            c=[z for z in ent if z[0]-1<=s<=z[1]]
            if not c: continue
            r=R['7+' if m>=7 else '3-6','draw' if s<d-1 else 'first 15 s of stand' if s<d+15 else 'later']
            r[0]+=S[s]['tank']; r[1]+=sum(ROWS[z[2]][0] for z in c); r[2]+=S[s]['others']; r[3]+=sum(ROWS[z[2]][1] for z in c); r[4]+=1
        for z in ent: pass
for k,r in sorted(R.items()): print(k,r[4],'s reach tank',round(r[0]/r[1],2),'others',round(r[2]/max(r[3],1),2))
