# the +24 log and our runs: melee swings of the two melee dealers on the Terra Rumbler while its ward stands and while not (creatures of pull 27 and its like)
import pickle,json,collections as C
def windows(ts):
    ts=sorted(set(ts)); w=[]
    for t in ts:
        if w and t-w[-1][1]<4.5: w[-1][1]=t
        else: w.append([t-2.,t])
    return w
def show(name,tick,sw):
    W=windows(tick); on=lambda t:any(a<=t<=b for a,b in W); near=lambda t:any(a-12<=t<=b+12 for a,b in W); c=C.Counter()
    for t,w,n in sw:
        if near(t): c[w,on(t),n==241911]+=1
    print(name,'ward stood %.0f s in %d wards'%(sum(b-a for a,b in W),len(W)),{w:'on it while the ward stands %d of %d, else %d of %d'%(c[w,True,True],c[w,True,True]+c[w,True,False],c[w,False,True],c[w,False,True]+c[w,False,False]) for w in sorted({k[0] for k in c})})
if __name__!="__main__": raise SystemExit
r=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903rg/work/ref.json'))
show('log +24',[x[0] for x in r['taken'] if 1296519 in x],[(t,w,n) for t,w,n,k,sp,am in r['done'] if sp==1 and w in('Arms','Subtlety','Blood')])
for s in('qr','qz','rg'):
  for k in('ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{s}/{k}.pkl','rb')); mem=P['mem']; EV=P['ev']
    show(s+k,[e[0] for e in EV if e[2]=='damage' and e[3]=='taken' and e[4].get('spell')==1296519],[(e[0],mem.get(e[1]),e[4].get('target_entry')) for e in EV if e[2]=='damage' and e[3]=='white' and mem.get(e[1]) in('Arms','Subtlety','Blood')])
    if k=='ab' and s=='qr': print(json.dumps(next(e for e in EV if e[2]=='damage' and e[3]=='white')[4])[:500])
