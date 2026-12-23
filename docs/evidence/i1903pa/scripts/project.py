"""project.py GUIDE: projected seconds of the keystone routes. Burn: each gather's health at +20 (the +24 log's maximum health / 1.1^4), its creatures
dying one after another at the party's recorded damage a second by number living (tables/budget.txt, keys aa, ab, ad); a gather is cut at CAP creatures.
Walk: navmesh yards between the packs in route order at 7 yd a second. The key's time: the recorded mean of route blood plus the difference."""
import re, sys
import csv, math
exec(open("legs.py").read().split("if __name__")[0])
HP={241813:27.2,241816:24.4,245752:24.4,241808:31.2,241809:6.5,241814:24.4,245855:40.7,241874:23.4,241872:29.9,241876:25.8,241911:24.4,241869:54.3,250478:27.2,245146:46.2,245145:25.8,245143:27.2,245190:21.7,245139:24.4,244889:65.2}
KEY={"aa":((717,1672,2007,3351),1966),"ab":((752,1790,1711,3943),1953),"ad":((766,1818,2329,4875),2137)}
G=open(sys.argv[1]).read(); L.G=L.raster()
def route(n):
    pulls={int(m[1]):[int(x) for x in m[2].split(",")] for m in re.finditer(rf"^route keystone/{n} (\d+) spawn ([\d,]+)",G,re.M)}
    chains=[[int(x) for x in m[1].split(",")] for m in re.finditer(rf"^pull \d+ of {n} spawn ([\d,]+)",G,re.M)]
    out=[]; seen=set()
    for k in sorted(pulls):
        c=next((c for c in chains if pulls[k][0] in c),None)
        if c is None: out.append([k])
        elif id(c) in seen: out[-1].append(k)
        else: seen.add(id(c)); out.append([k])
    return pulls,out
def burn(spawns,rate):
    h=sorted((HP[int(SP[s]["id"])]/1.1**4 for s in spawns)); n=len(h); t=0; prev=0
    for i,x in enumerate(h):   # equal damage on every living creature
        k=n-i; r=rate[0] if k<4 else rate[1] if k<8 else rate[2] if k<12 else rate[3]
        t+=(x-prev)*k*1000/r; prev=x
    return t
def walk(pulls):
    P2={k:[SP[s] for s in v] for k,v in pulls.items()}; c={k:tuple(sum(float(r[a]) for r in v)/len(v) for a in "xyz") for k,v in P2.items()}; yd=0; ks=sorted(c)
    for a,b in zip(ks,ks[1:]):
        w=L.search(c[a],c[b],[(0,0)],0,2.5); yd+= w[0] if w and abs(c[a][2]-c[b][2])<70 and math.dist(c[a][:2],c[b][:2])<450 else 0
    return yd
res={}
for n in ("blood","wide"):
    p,g=route(n); yd=walk(p); hp=sum(HP[int(SP[s]["id"])] for v in p.values() for s in v)
    for cap in (99,16,10):
        for k,(rate,fin) in KEY.items():
            t=0
            for ch in g:
                part=[]
                for q in ch:
                    if part and len(part)+len(p[q])>cap: t+=burn(part,rate); part=[]
                    part=part+p[q]
                t+=burn(part,rate)
            res[n,cap,k]=t+yd/7
        print(n,"| packs",len(p),"| creatures",sum(map(len,p.values())),f"| health at +24 {hp:.0f} M | walk {yd:.0f} yd | gathers cut at {cap} | burn+walk",{k:round(res[n,cap,k]) for k in KEY})
for cap in (99,16,10):
    d={k:res["wide",cap,k]-res["blood",cap,k] for k in KEY}; print("cut at",cap,"| wide less blood",{k:round(v) for k,v in d.items()},"| key seconds: blood",{k:KEY[k][1] for k in KEY},"wide",{k:round(KEY[k][1]+d[k]) for k in KEY},"mean",round(sum(KEY[k][1] for k in KEY)/3),round(sum(KEY[k][1]+d[k] for k in KEY)/3))
