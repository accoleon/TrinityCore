"""sizes.py LOGDIR OURS.pkl: each damage spell's hit before mitigation in the logs over its DB2 base points (one constant for trash, one for bosses, when the
spell deals its data's damage), our largest hits beside it (thousands, brought to +24 by the ratio of the two levels), and melee swings a second with their sizes."""
import sys,glob,pickle,subprocess,re,collections as C,statistics as S
sys.path.insert(0,__file__.rsplit("/",1)[0]); from common import log
W="/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2"
L=[log(p) for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl"))]; O=pickle.load(open(sys.argv[2],"rb")); BOSS={241812,244100,246404,244889}; SC=1.549
q=lambda v,p:sorted(v)[int(p*(len(v)-1))]/1e3
h=C.defaultdict(list); o=C.defaultdict(list); nm={}
for r in L:
    nm.update(r["abil"]); nm.update({("e",k):v for k,v in r["names"].items()})
    for x in r["hits"]:
        if x[5]>0: h[x[1][0],x[2],x[9]].append(x[5])
for r in O:
    for x in r["hits"]:
        if x[5]>0: o[x[1][0],x[2],x[9]].append(x[5]*(SC if r["level"]==20 else 1))
def points(s):
    t=subprocess.run([W,"find","SpellEffect","--where",f"SpellID={s}"],capture_output=True,text=True).stdout
    return [(float(m[1]),"aura"+(re.search(r"EffectAura=(\d+)",l) or [0,"-"])[1],"eff"+(re.search(r" Effect=(\d+)",l) or [0,"-"])[1],(re.search(r"DifficultyID=(\d+)",l) or [0,"0"])[1]) for l in t.splitlines() if (m:=re.search(r"EffectBasePoints=([-\d.]+)",l))]
print("entry spell name | logs hit | base points (aura, effect, difficulty) | logs hit / points | ours median, 99% , 99% / logs")
for k in sorted({k for k in set(h)|set(o) if k[1]!=1 and k[0] and k[0]>200000}):
    P=points(k[1]); m=S.median(h[k])/1e3 if h[k] else 0; b=[p for p in P if p[0]>0]
    print(k[0],k[1],nm.get(k[1]),"tick" if k[2] else "","| %.0f"%m,"|",b,"|"," ".join("%.1f"%(m/p[0]) for p in b),"|",("%.0f %.0f  %.2f"%(q(o[k],.5),q(o[k],.99),q(o[k],.99)/m if m else 0)) if o[k] else "-",f"(n {len(h[k])} / {len(o[k])})")
print("\nmelee: swings a unit-second in the fight, landed share, size quantiles 10 25 50 75 90")
def mel(RR,sc):
    D=C.defaultdict(lambda:[0,0,0.,[]])
    for r in RR:
        for k,(e,a,b,d) in r["units"].items(): D[e][2]+=max(0,(d or b)-a)
        for x in r["hits"]:
            if x[2]==1 and x[4]=="tank":
                d=D[x[1][0]]; d[0]+=1
                if x[5]>0: d[1]+=1; d[3].append(x[5]*(SC if sc and r["level"]==20 else 1))
    return D
a,b=mel(L,0),mel(O,1)
f=lambda d:"%.2f/s %.2f %s"%(d[0]/max(d[2],1),d[1]/max(1,d[0]),[round(q(d[3],p)) for p in(.1,.25,.5,.75,.9)]) if d[3] else "-"
for e in sorted(e for e in set(a)|set(b) if e and e>200000 and (a[e][3] or b[e][3])): print(e,nm.get(("e",e)),"| logs",f(a[e]),"| ours",f(b[e]))
