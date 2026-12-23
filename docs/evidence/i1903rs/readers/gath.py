"""gath.py: Arms' lost seconds while the tank gathers, by what Arms does: strikes, walks or stands; its distance to its wait spot; the wait spot's to the pack; and the yards to the tank."""
import bisect,collections as C,ev,math
from far3 import S,at
from off import packs
import pickle
sec=pickle.load(open('off.pkl','rb'))
for g in('rga','rgb'):
    A=C.Counter(); EP=[]
    for k in sorted({r[0] for r in sec[g]}):
        P=packs(k); T=[p[0] for p in P]; x=S[k]; pa,pb=sorted(x.s['pos']['Arms']),sorted(x.s['pos']['Blood'])
        W=[(t,p) for t,s,n,by,X,Y,z,p in ev.rows(k,"type='order' and payload like '%pull_chain%'") if s=='Arms' and p.get('kind')=='pull_chain' and p['state'] in('issued','cancelled','landed','expired')]
        sh=[]
        for t,s,n,by,X,Y,z,p in ev.rows(k,"type='order' and payload like '%\"shelter\"%'"):
            if s=='Arms' and p.get('kind')=='shelter':
                if p['state']=='issued': sh.append([t,1e9])
                elif p['state'] in('landed','expired','cancelled','refused','missed') and sh: sh[-1][1]=min(t,sh[-1][1])
        hits=x.hit['Arms']
        for r in sec[g]:
            if r[0]!=k or r[4]<=.05: continue
            t=r[1]; j=min(len(P)-1,bisect.bisect_left(T,t))
            if P[j][2].get('stand') or any(a<=t<=b for a,b in sh): continue
            a0=at(pa,t-.5); a1=at(pa,t+.5); b0=at(pb,t-.5); b1=at(pb,t+.5)
            if not(a0 and a1 and b0 and b1): A['?']+=r[4]; continue
            va=math.dist(a0[:2],a1[:2]); vb=math.dist(b0[:2],b1[:2]); d=math.dist(a1[:2],b1[:2])
            w=None
            for tt,p in reversed(W):
                if tt<=t: 
                    if p['state']=='issued': w=p
                    break
            ds=math.dist(a1[:2],(w['spot_x'],w['spot_y'])) if w and w.get('spot_x') else None
            h=len(hits.get(int(t),()))
            key=('strikes' if h else 'walks' if va>2.5 else 'stands', 'tank walks' if vb>2.5 else 'tank stands', 'far' if d>25 else 'mid' if d>12 else 'near', (w['step'] if w else 'no order')+(' at spot' if ds is not None and ds<4 else ''))
            A[key]+=r[4]
            if EP and EP[-1][0]==k and t-EP[-1][2]<=2 : EP[-1][2]=t; EP[-1][3]+=r[4]; EP[-1][4][key[0]+'/'+key[3]]+=1
            else: EP.append([k,t,t,r[4],C.Counter({key[0]+'/'+key[3]:1}),round(d),round(vb,1)])
    print('==',g,round(sum(A.values()),1))
    for a,b in A.most_common(16): print('  ',a,round(b,1))
    for e in sorted(EP,key=lambda e:-e[3])[:14]: print('     ',e[0],round(e[1]),round(e[2]-e[1]),round(e[3],1),dict(e[4]),e[5],e[6])
