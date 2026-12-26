"""allcasts.py LOG.pkl OURS.pkl...: every spell each member cast from the causeway's first contact to the second Warbringer's death: the log's count and times, and beside it the median count of our keys, both a minute."""
import pickle,sys,collections as C,statistics as st
from cw import pack
def got(f):
    d=pickle.load(open(f,'rb')); p=pack(d)
    if not p: return None
    cr,s,W=p; e=W[1][1]['dead']; o=C.defaultdict(list); names={}
    if d['side']=='log':
        for t,y,m,n,i,tg,me in d['casts']:
            if y=='cast' and s<=t<=e and isinstance(m,str) and me: o[m,i].append(t-s); names[i]=n
    else:
        for t,m,ff,y,p in d['rows']:
            if y in('cast_verified','cast_unverified') and p.get('spell') and s<=t<=e: o[m,p['spell']].append(t-s)
    return o,e-s,names
if __name__=='__main__':
    L,dl,ln=got(sys.argv[1]); O=[g for g in map(got,sys.argv[2:]) if g]; nm=dict(ln)
    for o,_,n in O: nm.update({k:v for k,v in n.items() if v and k not in nm})
    print(f'log {dl:.0f} s, ours median {st.median(x[1] for x in O):.0f} s')
    for m in sorted({k[0] for k in L}):
        print('==',m,'casts a minute, log',round(60*sum(len(v) for k,v in L.items() if k[0]==m)/dl,1),'ours',round(st.median(60*sum(len(v) for k,v in o.items() if k[0]==m)/d for o,d,_ in O),1))
        ks={k for k in L if k[0]==m}|{k for o,_,_ in O for k in o if k[0]==m}
        for k in sorted(ks,key=lambda k:-max(60*len(L.get(k,[]))/dl,st.median(60*len(o.get(k,[]))/d for o,d,_ in O))):
            q=[60*len(o.get(k,[]))/d for o,d,_ in O]; a=60*len(L.get(k,[]))/dl
            if a or st.median(q)>0: print(f"   {k[1]:>8} {str(nm.get(k[1]))[:26]:26s} log {len(L.get(k,[])):3d} ({a:4.1f}) ours {st.median(q):5.1f} | log at "+' '.join(f'{t:.0f}' for t in L.get(k,[])[:14]))
