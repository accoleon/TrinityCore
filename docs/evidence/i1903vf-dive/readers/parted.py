"""parted.py FILE.sqlite...: the seconds a member (no tank) bleeds from Razor Dive farther than 40 yd from its healer, and the seconds a damage dealer is shot at by Earth Bolt
farther than 40 yd from healer and tank; the logs beside it; health lost there."""
from dives import *
def row(n,L):
    a=b=c=lo=0;worst=[]
    for K in L:
        he=next(g for g in K['members'] if K['members'][g][2]=='healer');ta=next(g for g in K['members'] if K['members'][g][2]=='tank')
        yd=lambda p,o:((p[1]-o[1])**2+(p[2]-o[2])**2)**.5 if p and o else 0
        for x in K['taken']:
            if K['members'][x[1]][2]!='dps': continue
            if x[4]==BLEED:
                a+=1
                if yd(near(K,x[1],x[0]),near(K,he,x[0]))>40: b+=1
            if x[4]==1241214 and x[0]<K['end']:
                p=near(K,x[1],x[0])
                if yd(p,near(K,he,x[0]))>40 and yd(p,near(K,ta,x[0]))>40: c+=1;lo+=(x[5]+x[6])/(x[9] or 1e9);worst.append((K['label'],round(x[0])))
    print(f"{n}: parties {len(L)} | bleed seconds of damage dealers {a/len(L):.0f} a party, out of the healer's reach {b/max(1,a):.0%} | Earth Bolts at a member far from both {c/len(L):.1f} a party, {lo/len(L):.0%} of a maximum health")
if __name__=='__main__':
    A=[log(r) for r in RUNS if r not in('22759760','27702609')];row('logs +20 to +22',[K for K in A if 20<=K['level']<=22]);row('logs +23 to +25',[K for K in A if K['level']>=23])
    for f in sys.argv[1:]:
        L=keys(f)
        for r in sorted({K['route'] for K in L}): row(pathlib.Path(f).stem+' '+r,[K for K in L if K['route']==r])
