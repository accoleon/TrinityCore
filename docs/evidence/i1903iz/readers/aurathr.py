"""aurathr.py FILES: members but the Tank after bellows 2+, no defensive: the lowest point of what the bleed (and spores) takes with a tenth healed a second, by class of value, and who died."""
import pickle,sys,collections as C
R=C.Counter();D=C.Counter()
for f in sys.argv[1:]:
    for p in pickle.load(open(f,'rb')):
        for b in p['bel'][1:]:
            for s in p['M']:
                if s=='Tank': continue
                tk=[e for e in p['taken'] if e[1]==s and b-.1<=e[0]<b+9]
                if not tk or tk[0][2] not in(1234681,1235125) or tk[0][6]<=0: continue
                if any(m==s and k in('Barkskin','SurvInst','Astral','DbtS') and b-8<x<b+3 for x,m,k in p['own']): continue
                h=tk[0][6];t0=tk[0][0];cum=0;low=h
                for e in tk[1:]:
                    cum+=e[4];low=min(low,h-cum+.1*(e[0]-t0))
                died=any(m==s and b-.2<=x<b+9 for x,m in p['died'])
                k=min(max(int(low*100//10*10),-60),60);R[s,k]+=1;D[s,k]+=died
for s in('Feral','Healer','Arms','Outlaw'): print(s,' '.join(f"{k}:{D[s,k]}/{R[s,k]}" for k in range(-60,70,10) if R[s,k]))
