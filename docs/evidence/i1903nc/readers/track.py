"""track.py PICKLES TREE KEY AT SPAWN: the patrol's place on its path (docs/evidence/i1903fu/patrols.tsv) for 60 s from AT, fitted to its distances from the tank in
the rows of the 40 s round AT; one "sec x y" line a second, the fit's mean error on stderr."""
import sys,math,pickle
sys.argv=[sys.argv[0]]+sys.argv[1:]
sys.path.insert(0,sys.argv[2]+"/docs/evidence/i1903mt/readers"); sys.path.insert(0,sys.argv[2]+"/docs/evidence/i1903mj/readers")
import patrol_replay as R
P=pickle.load(open(f"{sys.argv[1]}/{sys.argv[3]}.pkl","rb")); at=float(sys.argv[4]); s=int(sys.argv[5]); T=R.paths(sys.argv[2])[s]
O=[(e[0],e[5],e[6],e[4]["patrol_yd"]) for e in P["ev"] if abs(e[0]-at)<20 and e[2]=="pull" and e[4].get("spawn_id")==s and e[4].get("patrol_yd") and e[5]]
fit=min((sum(abs(math.dist(R.place(T,t+k*.5),(x,y))-yd) for t,x,y,yd in O)/len(O),k*.5) for k in range(int(T[-1][0]*2)))
print("fit",round(fit[0],1),"yd of",len(O),"rows",file=sys.stderr)
for i in range(61): x,y=R.place(T,at+fit[1]+i); print(i,round(x,1),round(y,1))
