import csv,math,re,sys
B="/home/accoleon/wowmidnight-runtime/evidence/i1903pa/"
SP={r["guid"]:r for r in csv.DictReader(open(B+"spawns.tsv"),delimiter="\t")}
PT={r["PathId"]:[tuple(map(float,q.split()[:2])) for q in r["w"].split(" | ")] for r in csv.DictReader(open(B+"paths.tsv"),delimiter="\t")}
def segd(p,a,b):
    dx,dy=b[0]-a[0],b[1]-a[1]; l=dx*dx+dy*dy; t=0 if not l else max(0,min(1,((p[0]-a[0])*dx+(p[1]-a[1])*dy)/l)); return math.hypot(p[0]-a[0]-t*dx,p[1]-a[1]-t*dy)
g=open(sys.argv[1]).read()
HOST={241869,241814,241872,241874,241876,245146,241816,245752,244889,245190,245143,245855,245139,241911,241808,241809,250478,241813,245145}
routed={int(m[1]):m[2].split(",") for m in re.finditer(r"^route keystone/wide (\d+) spawn ([\d,]+)",g,re.M)}
print("passage | way point | creature | spawn yd | patrol yd | pulled by route wide")
for m in re.finditer(r"^passage keystone/wide (\d) before (\d+) spawn (\S+) (.*?) by ",g,re.M):
    done={s for k,v in routed.items() if k<int(m[2]) for s in v}
    pts=[tuple(map(float,q.split()[:3])) for q in re.findall(r"(?:way|jump) ([-\d. ]+)",m[4])]
    for i,p in enumerate(pts):
        near=[]
        for s,r in SP.items():
            if int(r["id"]) not in HOST or s in done or abs(float(r["z"])-p[2])>25: continue
            d=math.hypot(float(r["x"])-p[0],float(r["y"])-p[1]); pd=None
            if s in PT or r["p"] in PT:
                w=PT.get(s) or PT[r["p"]]; pd=min([segd(p,a,b) for a,b in zip(w,w[1:])] or [math.hypot(w[0][0]-p[0],w[0][1]-p[1])])
            near.append((min(d,pd if pd is not None else d),s,d,pd))
        for _,s,d,pd in sorted(near)[:2]: print(m[1],"|",*p[:2],"|",SP[s]["id"],s,"| %.1f |"%d,"-" if pd is None else "%.1f"%pd,"|",next((f"pull {k}" for k,v in routed.items() if s in v),"passage" if s in m[3] else "no"))
