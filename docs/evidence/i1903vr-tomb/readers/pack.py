"""pack.py: the ridge pack by creature, equal bounds for logs, whole keys and staged fights. The pack is every creature that is struck before the Avatar's death and was
struck first no later than 45 s after the Avatar's first blow; per creature its first and last blow after the Avatar's first blow, health taken, who struck last."""
from ev import *
import sys
L,O=allsets();N=[(d+S['label'],S) for d in('wc','wd') for S in base.keys(d)]
def pack(S,late=45):
    a=[r[0] for r in S['dealt'] if r[3]==241869 and r[0]>=S['from']-1];lo,hi=a[0],a[-1];f={};l={};dm=C.Counter();ent={}
    for r in S['dealt']:
        if r[0]<S['from']-1: continue
        f.setdefault(r[2],r[0]);l[r[2]]=r[0];dm[r[2]]+=r[5];ent[r[2]]=r[3]
    P=[u for u in f if f[u]<=min(hi,lo+late) and l[u]>=lo and dm[u]>2e5 and ent[u]!=246591]
    return lo,hi,{u:(ent[u],f[u]-lo,l[u]-lo,dm[u]) for u in P},f,l,ent
nm={}
if __name__=='__main__':
    for lab,X in(('logs',L),('ul',[x for x in O if x[0].startswith('ul')]),('whole keys',O),('staged blood',[x for x in N if 'blood' in x[1]['route']]),('staged log-22980036',[x for x in N if 'blood' not in x[1]['route']]),('staged',N)):
        E=C.defaultdict(list);tot=[];old=[];last=C.Counter();dps=[]
        for n,S in X:
            lo,hi,P,f,l,ent=pack(S)
            for u,(e,a,b,d) in P.items(): E[e].append((a,b,d));nm[e]=S['unit'].get(u,(0,'?'))[1]
            end=max(b for e,a,b,d in P.values());tot.append(end);last[max(P.values(),key=lambda x:x[2])[0]]+=1;old.append(fight(S)[2]-lo)
            dps.append(sum(r[5] for r in S['dealt'] if lo<=r[0]<=lo+end)/end/1e6)
        print('==',lab,len(X),'pack s median/mean %.0f/%.0f'%(st.median(tot),st.mean(tot)),'| README bound %.0f/%.0f'%(st.median(old),st.mean(old)),'| M damage a second %.2f'%st.mean(dps),'| creatures %.1f'%st.mean([sum(1 for _ in pack(S)[2]) for n,S in X]),'| last to die',{nm[e]:c for e,c in last.most_common(4)})
        for e,v in sorted(E.items(),key=lambda x:-len(x[1])):
            if len(v)>=len(X)*.2: print('   %-24s %d n %.1f a fight, begin %.0f, end %.0f (p90 %.0f), M %.1f'%(nm[e],e,len(v)/len(X),st.median(x[0] for x in v),st.median(x[1] for x in v),sorted(x[1] for x in v)[int(.9*len(v))],st.mean(x[2] for x in v)/1e6))
