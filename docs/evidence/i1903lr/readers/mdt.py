import re,pickle,numpy as np
s=open("/home/accoleon/wowmidnight-runtime/stacks/client-template/client-71586/_retail_/Interface/AddOns/MythicDungeonTools/Midnight/DenOfNalorakk.lua").read()
W=[241869,241872,241874,241876,241911,250478]
SP=[t for t in pickle.load(open("work/sp.pkl","rb")) if t[1] in W]
M=[]
for b in re.split(r'\n    \["id"\] = ',s)[1:]:
    i=int(b.split(",")[0])
    if i in W:
        for c in re.findall(r'\{\s*\["x"\] = ([-\d.]+),\s*\["y"\] = ([-\d.]+),(.*?)\n      \}',b,re.S):
            g=re.search(r'\["g"\] = (\d+)',c[2]); M.append((i,float(c[0]),float(c[1]),int(g[1]) if g else 0))
P=np.array([(465.03104910299,-250.18225807808)]); 
# iterative closest-point affine from an initial guess by 180/rotation: world x falls with mdt? use two anchors
anch=[((465.031,-250.182),(4441.9,-5512.7)),((318.967,-211.107),(4498.1,-5333.9)),((372.524,-202.548),(4519.6,-5395.2))]
A=np.array([[a[0],a[1],1] for a,_ in anch]); B=np.array([w for _,w in anch]); T=np.linalg.lstsq(A,B,rcond=None)[0]
for it in range(20):
    pr=[]
    for i,x,y,g in M:
        w=np.array([x,y,1])@T; c=[(np.hypot(w[0]-q[2],w[1]-q[3]),q) for q in SP if q[1]==i]; d,q=min(c,key=lambda z:z[0]); pr.append((d,q,x,y,i,g,w))
    good=[p for p in pr if p[0]<max(6,np.median([p[0] for p in pr])*1.5)]
    T=np.linalg.lstsq(np.array([[p[2],p[3],1] for p in good]),np.array([p[1][2:4] for p in good]),rcond=None)[0]
print(T,len(good))
for d,q,x,y,i,g,w in sorted(pr,key=lambda p:p[5]): print(g,i,"mdt->(%.0f,%.0f)"%tuple(w),"ours",q[0],"(%.0f,%.0f) %.1f yd"%(q[2],q[3],d))
print("not in mdt",[q[0] for q in SP if q[0] not in {p[1][0] for p in pr}])
