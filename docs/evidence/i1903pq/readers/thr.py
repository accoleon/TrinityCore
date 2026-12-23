# tank threat per damage: assist / threat_hold lines beside the damage done to that creature entry
import pickle,re,collections as C,glob
r=C.Counter()
for f in sorted(glob.glob('pk/n*/a*.pkl')):
    P=pickle.load(open(f,'rb'))
    n=0
    for e in P['ev']:
        if (e[2],e[3])==('target','threat_hold'):
            r[e[4]['what']]+=1
            if n<6: print(f[-9:-4],round(e[0],1),P['mem'].get(e[1]),{k:(round(v) if isinstance(v,float) else v) for k,v in e[4].items()}); n+=1
print(r)
