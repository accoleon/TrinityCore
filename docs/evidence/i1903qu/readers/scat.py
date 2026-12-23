"""scat.py: per entry, deviation over mean of one creature's damage on one member beside the tank in 5 s windows (from its 3rd second to its death), and which spells; ours and the two logs"""
import sys,pickle,collections as C,statistics as S,json
sys.path.insert(0,'/tmp/qu/docs/evidence/i1903qf/readers'); import mj
want=[250478,241869,241876,241911,246591,245146,241813,241816,241814,245855,241808,245145,244889]
L=pickle.load(open('w/lite.pkl','rb')); W=5
acc=C.defaultdict(list); raw=C.defaultdict(lambda:C.defaultdict(float)); 
for P in mj.load('w/p'):
    s=L['qf'+P['s']]; T=next(g for g,x in P['mem'].items() if mj.role(x)=='tank')
    H=C.defaultdict(C.Counter); sp=C.defaultdict(C.Counter)
    dead=[(e[0],e[1]) for e in P['ev'] if e[2]=='death' and e[3] in('died','revived')]
    for e in P['ev']:
        d=e[4]
        if e[2]=='damage' and e[3]=='taken' and d.get('source_entry') in want and e[1]!=T:
            H[d['source_guid'],e[1]][int(e[0])]+=d['damage']+d.get('absorbed',0)
    for g,(a,b) in s['life'].items():
        en=s['ent'][g]
        if en not in want or b-a<15: continue
        for m,sp_ in P['mem'].items():
            if m==T: continue
            h=H.get((g,m),{}); w=[sum(h.get(i+j,0) for j in range(W))/W for i in range(int(a)+4,int(b)-W)]
            if w: acc[P['lv'],en].append(w)
for k in sorted(acc,key=lambda x:(x[1],x[0])):
    v=[x for w in acc[k] for x in w]; m=S.mean(v); 
    # within-creature deviation around the entry mean
    if m: print(k,'series',len(acc[k]),'windows',len(v),'mean/member/s',round(m),'dev/mean',round(S.pstdev(v)/m,2),'scatter/1.22',round(S.pstdev(v)/m/1.22,2),'p95/mean',round(sorted(v)[int(.95*len(v))]/m,2))
