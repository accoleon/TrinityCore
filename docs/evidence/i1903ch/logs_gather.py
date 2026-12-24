"""The logged runs over the snow field gather's window: seconds to the stand, party damage and creatures in the fight per 10 s, until the gather is dead, deaths, yards per 10 s.
A creature is in the fight from the first to the last damage it takes from the party; the stand is the first second from which the tank stays within 12 yd for 8 s, after +8 s."""
import sys,os,math,collections,statistics as st,bisect
os.environ.setdefault("CLAUDE_JOB_DIR","/home/accoleon/.claude-personal/jobs/25936b7b")
def interp(s,t,gap=4):
    i=bisect.bisect_left(s,(t,))
    if i==0 or i==len(s): return None
    a,b=s[i-1],s[i]
    if b[0]-a[0]>gap*2: return None
    f=(t-a[0])/((b[0]-a[0]) or 1); return (a[1]+f*(b[1]-a[1]),a[2]+f*(b[2]-a[2]))
sys.argv=["x","none"]; src=open(os.environ["CLAUDE_JOB_DIR"]+"/tmp/foc2.py").read().split("def show")[0]; exec(src)
A=[]
for rid in ("26968381","26976463","27177711","27217303","27263458","26582959"):
    r=m.resolve_ref(rid,m.WclCache(m.runtime_root()/"cache"/"warcraftlogs")); p=r.players(); ac,_=r.master(); pos=r.positions()
    E=[e for e in m.ref_damage_events(r,0,None) if e["type"]=="damage"]
    t0=min(r.fs(e["timestamp"]) for e in E if ac.get(e.get("targetID"),{}).get("gameID") in(241874,241876,241872,241911) and e.get("sourceID") in p)
    role={k:v["spec"].split("-")[1] for k,v in p.items()}; tk=[k for k,v in role.items() if v in("Blood","Brewmaster","Guardian","Protection","Vengeance")][0]
    S={k:sorted({(x[0],x[1],x[2]) for x in (pos.get(f"{k}.0") or pos.get(str(k)) or [])}) for k in p}
    F={}; dm=[0]*8
    for e in E:
        t=r.fs(e["timestamp"])-t0; u=(e.get("targetID"),e.get("targetInstance",0))
        if e.get("targetID") in p or not -15<=t<=150: continue
        a=e.get("amount",0)+e.get("absorbed",0)
        if 0<=t<80: dm[int(t//10)]+=a/1e7
        F.setdefault(u,[t,t])[1]=t
    stand=None
    for t in range(8,80):
        q=[interp(S[tk],t0+t+j) for j in range(9)]
        if all(q) and max(math.dist(q[0],x) for x in q)<=12: stand=t; break
    G=[v for v in F.values() if v[0]<=(stand or 30)+8]; ends=sorted(v[1] for v in G)
    yd={x:[math.dist(a,b) for k in p if k!=tk for a in[interp(S[k],t0+x)] for b in[interp(S[tk],t0+x)] if a and b] for x in range(-20,80,10)}
    A.append(dict(dm=dm,alive=[sum(a<=t<b for a,b in G) for t in range(0,80,10)],stand=stand,pack=len(G),dead80=ends[int(len(G)*.8)-1],dead=ends[-1],yd=yd,dmg60=sum(dm[:6])/6))
    print(rid,p[tk]["spec"],"level",getattr(r,"level",None),"stand",stand,"pack",len(G),f"dead80 {ends[int(len(G)*.8)-1]:.0f} dead {ends[-1]:.0f} dmg60 {sum(dm[:6])/6:.2f}")
q=lambda v:"/".join(f"{sorted(v)[min(len(v)-1,int(len(v)*z))]:.0f}" for z in(.1,.5,.9)) if v else "-"
print("yards 10/50/90 %:"," | ".join(f"{x:+d}s "+q([y for a in A for y in a["yd"][x]]) for x in range(-20,80,10)))
print("damage M/s per 10 s:"," ".join(f"{st.mean(a['dm'][i] for a in A):.2f}" for i in range(8)),"| in the fight:"," ".join(f"{st.mean(a['alive'][i] for a in A):.1f}" for i in range(8)))
for k in("stand","pack","dead80","dead","dmg60"): print(k,f"{st.mean(a[k] for a in A if a[k] is not None):.2f}")
