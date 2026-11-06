import sys, math, collections
rows=[l.rstrip('\n').split('\t') for l in open(sys.argv[1])][1:]
excl={int(l.strip()) for l in list(open(sys.argv[2]))[1:] if l.strip()}
FOOT={255551,255552,255553,255554,255555,255556,255557,255558,255561,255562,255564,255565,255566,255568,255570,255571}
groups=collections.defaultdict(list); byg={}
for r in rows:
    g,e,x,y,z,ph,pg,sd,mt=r; g=int(g)
    rec=(g,int(e),float(x),float(y),float(z),int(mt)); byg[g]=rec
    groups[(int(e),ph,pg,sd)].append(rec)
dele=set(); cnt=collections.Counter()
for k,lst in groups.items():
    kept=[]
    for rec in sorted(lst):
        g,e,x,y,z,mt=rec
        if g in excl or mt==2: continue
        if any(math.dist((x,y,z),(kx,ky,kz))<2.0 for _,_,kx,ky,kz,_ in kept):
            dele.add(g); cnt[e]+=1
        else: kept.append(rec)
step1=set(dele)
for g in FOOT:
    assert byg[g][1]==36810
    if g not in dele: dele.add(g); cnt[36810]+=1
assert {255771,255782}<=step1 and not {255724,255728}&dele
assert all(g not in excl for g in FOOT), [g for g in FOOT if g in excl]
print("TOTAL",len(dele),"step1",len(step1))
for e,n in sorted(cnt.items(), key=lambda t:-t[1]): print(e,n)
open(sys.argv[3],'w').write(','.join(map(str,sorted(dele))))
