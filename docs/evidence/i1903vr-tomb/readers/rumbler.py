"""rumbler.py: the Terra Rumbler's share of the pack's length: damage on it while the Avatar lives and after it, the rate then, targets of the dealers after the Avatar's death, seconds without a blow on it,
Rumbling Ward (absorbs: the damage beyond its health)."""
from ev import *
from pack import pack
import sqlite3
L,O=allsets();N=[(d+S['label'],S) for d in('wc','wd') for S in base.keys(d)]
con={d:sqlite3.connect(f'file:../{d}/{d}.sqlite?mode=ro',uri=True) for d in('wc','wd','ul','uj','uq')}
con['uj'],con['uq']
def absorbed(n,S,u,a,b):
    if 'start' not in S: return None
    c=con[n[:2]];return c.execute('select sum(absorbed),sum(amount) from damage_done where run_id=? and target=? and t between ? and ? and guid in (%s)'%','.join(map(str,S['members'])),(S['run'],u,S['start']+a*1000,S['start']+b*1000)).fetchone()
for lab,X in(('logs',L),('whole keys',O),('staged',N)):
    T=C.defaultdict(list);tg=C.Counter();by=C.Counter();spc=C.defaultdict(list)
    for n,S in X:
        lo,hi,P,f,l,ent=pack(S);u=next((u for u in P if P[u][0]==241911),None)
        if u is None: continue
        end=P[u][2]+lo;B=[r for r in S['dealt'] if r[2]==u and r[0]<=end]
        T['health+absorb M'].append(sum(r[5] for r in B)/1e6)
        ab=absorbed(n,S,u,lo-40,end+1)
        if ab: T['absorbed M'].append((ab[0] or 0)/1e6)
        T['M before the Avatar died'].append(sum(r[5] for r in B if r[0]<=hi)/1e6)
        left=[r for r in B if r[0]>hi];T['s after'].append(max(0,end-hi));T['M after'].append(sum(r[5] for r in left)/1e6)
        if end>hi+5:
            T['rate on it after'].append(sum(r[5] for r in left)/1e6/(end-hi))
            al=[r for r in S['dealt'] if hi<r[0]<=end];T['rate on all after'].append(sum(r[5] for r in al)/1e6/(end-hi))
            for r in al: tg[ent[r[2]] in(241911,) and 'Rumbler' or S['unit'].get(r[2],(0,'?'))[1]]+=r[5]
            sec={int(r[0]) for r in left};T['seconds without a blow'].append(int(end)-int(hi)-len(sec))
            for g,m in S['members'].items():
                k=str(m[1]) if g!=S['tank'] else 'tank';spc[k].append(sum(r[5] for r in left if r[1]==g)/1e6/(end-hi))
        T['pack end'].append(end-lo);T['avatar'].append(hi-lo)
        al2=[r for r in S['dealt'] if lo<=r[0]<=hi];T['rate while it lives'].append(sum(r[5] for r in al2)/1e6/(hi-lo))
        T['alive as it dies'].append(sum(1 for v in P.values() if v[2]+lo>hi+3))
    print('==',lab,{k:'%.1f/%.1f'%(st.median(v),st.mean(v)) for k,v in T.items()})
    print('   targets after',[(k,round(v/sum(tg.values()),2)) for k,v in tg.most_common(5)]);print('   rate on it by spec',{k:(len(v),round(st.mean(v),2)) for k,v in sorted(spc.items(),key=lambda x:-len(x[1]))[:9]})
