"""ground.py: what member-seconds of escaping and walking round ground cost, by the ground's spell, at every count alive outside boss pulls: seconds, damage below the member's full rate, a key; and the health its hits take"""
import pickle,collections as C
from gap import S
import splitall as Z
for tag,ks in(('ours +24',[k for k in S if k[:3]=='rgb']),('ours +20',[k for k in S if k[:3]=='rga'])):
    st,full,P=Z.run(ks,True); idx={(k,i,q):(n,d) for k,i,n,q,x,d,mv in st}; L=C.Counter(); N=C.Counter(); E=C.Counter(); ex=C.Counter()
    for k in ks:
        X=Z.load(k); mem=X['mem']; on={}
        for e in X['ev']:
            q=mem.get(e[1]); d=e[4]
            if e[2]=='avoid' and e[3]=='hazard' and q:
                w=d['what']
                if w in('ground','escape_again','front_arc') and q not in on: on[q]=(int(e[0]),d.get('spell') or str(d.get('spell_id')),d.get('source')); E[on[q][1]]+=1
                elif w=='clear' and q in on:
                    a,sp,_=on.pop(q); b=min(int(e[0]),a+15)
                    for i in range(a,b+1):
                        z=idx.get((k,i,q))
                        if z: L[sp]+=(full.get((z[0],q),0)-z[1])/P[z[0]]; N[sp]+=1
        for e in X['ev']:
            d=e[4]
            if e[2]=='damage' and e[3]=='taken' and e[1] in mem and d.get('max_hp') and d.get('spell') in(1297701,1297699): ex[mem[e[1]]]+=1
    m=len(ks); print(tag,[(s,'escapes %.0f'%(E[s]/m),'member-s %.0f'%(N[s]/m),'lost %.1f s'%(L[s]/m)) for s,_ in L.most_common(9)],'Rotten Ground hits a key',{a:round(b/m) for a,b in ex.items()})
