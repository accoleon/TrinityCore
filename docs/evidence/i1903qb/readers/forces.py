import sys,json
sys.path.insert(0,'r')
import mj,keys
for d in ("new/p","no/p"):
  for P in mj.load(d):
    if P["lv"]!=20: continue
    o=keys.build(P); m=keys.marks(o["kill"],o["end"]); last=None
    L=[(round(e[0]),e[4].get("forces")) for e in P["ev"] if e[3]=="keystone_forces"]
    out=[x for i,x in enumerate(L) if m[4] and x[0]>=m[4]-5 and (i==0 or x[1]!=L[i-1][1])]
    before=[x for x in L if m[4] and x[0]<m[4]-5][-1:]
    print(d,P["s"],"sent",m[4],"nal",m[5],before,out)
P=next(mj.load("new/p",["aa"])); print(next(e for e in P["ev"] if e[3]=="keystone_forces"))
