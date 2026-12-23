"""phase.py: trash seconds with one to five creatures alive by the part of the fight they lie in: small (the fight never holds six), rise (before the first six), between, tail (after the last six); party rate there"""
import lib,collections as C
from gap import S,tot,deadset,wipes
def fights(s,T):
    al=[len([g for g in s.alive.get(i,()) if T[g]>1e6]) if s.fight[i] and not s.inboss[i] else 0 for i in range(s.n)]
    return al,[(a,b) for a,b in lib.spans([i for i in range(s.n) if al[i]],6)]
def phases(s):
    T=tot(s); al,F=fights(s,T); out=[]
    for a,b in F:
        six=[i for i in range(a,b+1) if al[i]>=6]
        for i in range(a,b+1):
            if not 0<al[i]<6: continue
            out.append((i,al[i],'small' if not six else 'rise' if i<six[0] else 'tail' if i>six[-1] else 'between'))
    return out,F,al
if __name__=='__main__':
    for nm in('26968381','22980036','rga','rgb','qza','qzb'):
        ks=[k for k in S if k.startswith(nm)]; c=C.Counter(); r=C.defaultdict(C.Counter); nf=C.Counter(); E=C.defaultdict(C.Counter)
        for k in ks:
            s=S[k]; P,F,al=phases(s)
            for a,b in F: nf['small' if max(al[a:b+1])<6 else 'big']+=1
            T=tot(s)
            for i,n,p in P:
                x=(p,'1-2' if n<3 else '3-5'); c[x]+=1
                for q in lib.SPECS: r[x][q]+=s.dmg[q].get(i,0)
                for g in s.alive[i]:
                    if T[g]>1e6: E[p][s.ent[g]]+=1
        m=len(ks); print(nm,'fights',{k:round(v/m,1) for k,v in nf.items()})
        for x in sorted(c): print('   %-8s %s %5.0f s  %.2f M/s  '%(*x,c[x]/m,sum(r[x].values())/c[x]/1e6),' '.join('%s %.0f'%(q[:4],r[x][q]/c[x]/1e3) for q in lib.SPECS))
        for p in E: print('      ',p,[(e,round(v/m)) for e,v in E[p].most_common(9)])
