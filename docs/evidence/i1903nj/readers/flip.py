"""flip.py DIR: the run-back patrol answers per party, member and burst (gap over 10 s): rows, span, first and last place, patrol distance."""
import sys,os,pickle,math
for f in sorted(os.listdir(sys.argv[1])):
    P=pickle.load(open(sys.argv[1]+"/"+f,"rb")); B={}
    for s,g,a,y,d,x,z in P["ev"]:
        if y=="patrol_pass" and d.get("walk")=="run_back":
            l=B.setdefault(g,[]); 
            if not l or s-l[-1][-1][0]>10: l.append([])
            l[-1].append((s,d["result"],x,z,d.get("patrol_yd"),d.get("spawn_id"),d["waited_ms"]))
    for g,l in B.items():
        for b in l:
            print(P["s"],P["mem"][g][:7],"%.1f-%.1f rows %d"%(b[0][0],b[-1][0],len(b)),"walked %.0f yd"%math.dist(b[0][2:4],b[-1][2:4]),"spawns",sorted({r[5] for r in b if r[5]}),"patrol %s..%s"%(b[0][4] and round(b[0][4]),[round(r[4]) for r in b if r[4]][-1]),"last",b[-1][1],"waited %.1f"%(b[-1][6]/1000))
