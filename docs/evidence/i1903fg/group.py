"""Per spell: the stacks before and after each consuming moment. Events within 150 ms are one moment; an 'applybuff' next proves 0."""
import sys
from candlist import *
W=150
def groups(s):
    out=collections.Counter(); ex=[]
    ev=db.execute("select code,fight,tgt,t,type,stack,src from e where abil=? and type like '%buff%' order by code,fight,tgt,t",(s,)).fetchall()
    by=collections.defaultdict(list)
    for r in ev: by[r[:3]].append(r[3:])
    for key,L in by.items():
        cur=None;i=0
        while i<len(L):
            j=i
            while j+1<len(L) and L[j+1][0]-L[i][0]<=W: j+=1
            g=L[i:j+1]; types=[x[1] for x in g]
            down=[x for x in g if x[1].startswith('remove')]
            up=[x for x in g if x[1].startswith('apply')]
            if down:
                nst=[x[2] for x in g if x[1]=='removebuffstack']
                after=0 if 'removebuff' in types and not up else min(nst or [0])
                if up: after='re'
                c=[a for a,dt in db.execute("select abil,t from e where code=? and fight=? and src=? and type='cast' and abil!=1 and t between ? and ? order by t desc",(key[0],key[1],g[0][3],down[0][0]-W,down[0][0]+30))]
                out[(cur,after,name.get(c[0]) if c else 'no cast')]+=1
                ex.append((key,g[0][0],cur,after,c,types)); cur=after if after!='re' else None
            else:
                cur=max([x[2] or 1 for x in up] or [cur or 0]) or None
            i=j+1
    return out,ex
if __name__=='__main__':
    for s in map(int,sys.argv[1:]):
        o,_=groups(s); print('###',s,name.get(s),'|',S.get(s)); 
        for k,v in o.most_common(14): print('  ',v,'%s -> %s'%k[:2],k[2])
