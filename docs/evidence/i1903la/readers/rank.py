"""rank.py LOGDIR OURS.pkl [OURS2.pkl]: each creature's ability by the damage a party's difference makes: hits a unit-minute in the seven logs (median, least-most)
and ours, times the logs' median hit before mitigation, over the logs' unit-minutes a run (millions a run). Hits land on the party, so a missing dodge or a stand
in the area counts; a melee row counts swings, landed or not."""
import sys,glob,pickle,collections as C,statistics as S
from common import log
L=[log(p) for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl"))]; nm={};ab={}
for r in L: nm.update(r["names"]); ab.update(r["abil"])
E={247301:246404}
def hpm(r):
    al=C.Counter(); n=C.Counter(); v=C.defaultdict(list)
    for k,(e,a,b,d) in r["units"].items(): al[e]+=max(0,(d or b)-a)
    for x in r["hits"]:
        e=E.get(x[1][0],x[1][0])
        if e is None and x[2] in (1255577,1242887,1243408): e=246404
        if x[2]==1235641: e=244100
        if x[2]==1263590: e=244759
        if x[5]>0 or x[2]==1: n[e,x[2]]+=1; v[e,x[2]].append(x[5])
    return al,n,v
A=[hpm(r) for r in L]; O=[[hpm(r) for r in pickle.load(open(f,"rb"))] for f in sys.argv[2:]]
keys={k for a in A for k in a[1]}|{k for g in O for a in g for k in a[1] if k[0] and k[0] in nm}
def med(g,k,least=60):
    w=[60*a[1][k]/a[0][k[0]] for a in g if a[0][k[0]]>=least]; return (S.median(w),min(w),max(w),len(w)) if w else None
rows=[]
for k in keys:
    a=med(A,k,20)
    if not a: continue
    h=S.median([y for x in A for y in x[2].get(k,[]) if y>0] or [y for g in O for x in g for y in x[2].get(k,[]) if y>0] or [0]); m=S.median(x[0][k[0]] for x in A)/60
    b=[med(g,k) for g in O]; d=[abs(x[0]-a[0])*m*h/1e6*(.56 if k[1]==1 else 1) for x in b if x]
    if not d: continue
    rows.append((max(d[:1]),k,h,a,b))
WHY={(245145,1246847):"corrected: dodged as in the logs",(241911,1296519):"party: 73.6 without idle stretches (swings.txt), first pulse, interval and the shield (ward.txt) equal",
(241874,1):"inside",(241869,1):"party: 19.7 against 19.4 without idle stretches (swings.txt)",(245148,1311572):"inside",(241876,1239871):"party: 56 of 63 logged Cryo Surges are dispelled at 1.1 s (dispels.txt), ours run on",
(241874,1265400):"party: follows landed swings, ours land 0.39 and the logs' 0.58 (0.42 with a Brewmaster)",(244100,1235549):"party: dispelled in the logs",(244889,1):"left: she swings between casts, 2 of 44 land",
(245855,1238725):"not split further; tick size and casts equal",(241813,1297701):"fewer members stand in the pool; tick size equal",(241869,1240280):"party: members in the strike",(244889,1247367):"party: members in the patch",
(245139,1246687):"party: missed interrupts",(241814,1241214):"party: missed interrupts",(241812,1235405):"known, not redone",(246404,1255577):"party: members an Echo touches",(241911,1):"party: 25.6 without idle stretches (swings.txt)",(250478,1252825):"corrected: see wind.txt"}
print("rank | creature | ability | hit before mitigation, thousands (logs) | hits a unit-minute: logs median (least-most) | before | after | verdict | millions a run")
for i,(d,k,h,a,b) in enumerate(sorted(rows,reverse=True),1):
    if len(b)>1 and k!=(245145,1246847): b[1]=None      # the second archive holds one stretch: its other rows are fragments of a pull
    x=b[-1] if len(b)>1 and b[-1] else b[0]; ok=x and a[1]*.95<=x[0]<=a[2]*1.05; band=x and a[0] and .75<=x[0]/a[0]<=1.33
    v="inside the logs' range" if ok else "within 0.75 to 1.33 of the median" if band else "outside"
    w=WHY.get(k); v=v if w in (None,"inside") else v+"; "+w
    print(i,"|",k[0],nm.get(k[0]),"|",k[1],"melee swings" if k[1]==1 else ab.get(k[1],"?"),"| %.0f | %.1f (%.1f-%.1f) |"%(h/1e3,*a[:3])," | ".join("%.1f"%x[0] if x else "-" for x in b),"|",v,"| %.1f"%d)
