import sys,itertools,math,collections as C; sys.path.insert(0,'r'); import mj
W={'Holy':1.75,'Blood':.5}; n=0; cov=C.Counter(); num=C.Counter(); own=C.Counter()
for s in("qf","no","po"):
  for P in mj.load("h/"+s):
    if P['lv']!=24: continue
    m=P['mem']
    for e in P['enc']:
        T=[]
        for x in P['ev']:
            if e[1]<=x[0]<=e[2] and (x[2],x[3])==('damage','taken') and x[4].get('spell')==1234734 and (not T or x[0]-T[-1]>12): T.append(x[0])
        for t in T:
            pos={}
            for x in P['ev']:
                if t-4<=x[0]<=t+1 and x[1] in m and x[4].get('x') is not None: pos[m[x[1]]]=(x[4]['x'],x[4]['y'])
            if len(pos)<4 or 'Blood' not in pos or 'Holy' not in pos: continue
            n+=1; c=list(pos.values())+[((a[0]+b[0])/2,(a[1]+b[1])/2) for a,b in itertools.combinations(pos.values(),2)]
            best=max(c,key=lambda q:sum(W.get(k,1) for k,p in pos.items() if math.dist(p,q)<=7))
            for k,p in pos.items():
                num[k]+=1; cov[k]+=math.dist(p,best)<=7; own[k]+=math.dist(p,pos['Blood'])<=8
print(n,{k:(num[k],"best %d%%"%(100*cov[k]/num[k]),"on the tank %d%%"%(100*own[k]/num[k])) for k in num})
