# area damage lost to coverage at packs lo..hi, by where the victim came from and what owns the feet
from lib import *
AR={'Rogue-Subtlety':(319175,197835,280720,282449),'Warrior-Arms':(845,50622,446005),'Shaman-Elemental':(77478,)}
lo,hi=int(sys.argv[1]),int(sys.argv[2])
for s in AR:
    tot=C.Counter();lost=C.Counter();n=C.Counter();allb=0;alll=0;dealt=0
    for g,r,X in srcs():
        if g!='ours' or s not in X: continue
        H=C.defaultdict(list);E={}
        for q,p in X.items():
            for x in p['d']: H[x[4]].append(x[0]);E[x[4]]=x[5]
        for v in H.values(): v.sort()
        B=base(X,s);G=X[s]['g']
        ev=[(t/1000-B,json.loads(p)) for t,p in db.execute("select t,payload from event where run_id=3 and guid=? and feature='target' and type='assist' order by t",(G,))]
        hz=[(t/1000-B,json.loads(p).get('what')) for t,p in db.execute("select t,payload from event where run_id=3 and guid=? and feature='avoid' and type='hazard' order by t",(G,))]
        T=[a for a,_ in ev]
        b=[]
        for x in X[s]['d']:
            if x[1] in AR[s]:
                if b and b[-1][0]==x[1] and x[0]-b[-1][1]<.06: b[-1][2].add(x[4]);b[-1][3]+=x[2]
                else: b.append([x[1],x[0],{x[4]},x[2]])
        for sp,t,hit,dm in b:
            if any(E[c] in BOSS for c in hit): continue
            al=set(hit)
            for c,v in H.items():
                if v[0]<=t<=v[-1]:
                    i=bisect.bisect_left(v,t+.0001)
                    if t-v[i-1]<4 and i<len(v) and v[i]-t<4: al.add(c)
            if not lo<=len(al)<=hi: continue
            i=bisect.bisect_right(T,t+.001)-1
            why='-'
            if i>=0:
                e=ev[i][1]; why=(e.get('aided') or 'drop') if e['what']=='attack' else 'drop:'+e.get('reason','')[:40]
                if 'controller' in e.get('reason',''): why+=' '+e['reason'].split('order')[0].replace("the controller's",'')
                if t-ev[i][0]>4: why+=' (4 s+)'
            L_=dm/len(hit)*(len(al)-len(hit)); L_=min(L_, dm*4)
            n[why]+=1;lost[why]+=L_;alll+=L_;dealt+=dm;allb+=1
    print('==',s,'batches',allb,'lost share of area damage %.0f%%'%(100*alll/(dealt+alll)))
    for w,v in lost.most_common(12): print('   %5.1f%% of the loss, %3.0f%% of the batches  %s'%(100*v/alll,100*n[w]/allb,w))
