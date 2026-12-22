import pickle,collections,statistics as st,bisect
exec(open('/tmp/fs/spells.py').read().split("rows=coll")[0])
def lowcurve(o,step=5):
    """per 0.2 s: the living members' last known health"""
    n=o['n']*step; role=o['role']; cur={}; out=[]
    ev=sorted((s,m,f) for m,v in o['hp'].items() if m in role for s,f in v); i=0; cur={m:1. for m in role}
    for j in range(n):
        while i<len(ev) and ev[i][0]<=j/step: cur[ev[i][1]]=ev[i][2]; i+=1
        out.append(dict(cur))
    return out
if __name__=='__main__':
    BL=((.8,2),(.6,.8),(.4,.6),(-1,.4)); tab=collections.defaultdict(collections.Counter); S=collections.Counter(); H=collections.Counter(); HR=collections.Counter(); HL=collections.Counter(); LS=collections.Counter()
    KK=['ref +24','ours','dn+dj']
    for o in O:
        if o['mx']<7 or (o['set']=='ref' and o['label']!='+24'): continue
        ks=[key(o)]+(['dn+dj'] if o['set'] in('dn','dj') else []); hd=[t for t,m in o['dead'] if m==o['h']]; hd=hd[0] if hd else 1e9
        L_=lowcurve(o); lo=[]; who=[]
        for j,c in enumerate(L_):
            up={m:v for m,v in c.items() if v>0}; s=j//5
            if s<len(o['alive']) and o['alive'][s]>=7 and j/5<hd and up:
                m=min(up,key=up.get); v=up[m]; b=next(i for i,(x,y) in enumerate(BL) if x<=v<y)
                lo.append(b); who.append(m); 
                for k in ks: S[k,b]+=.2; LS[k,b]+=sum(o['loss'][s])*.2
            else: lo.append(None); who.append(None)
        for a,z,sp in o['casts']:
            j=int(a*5)
            if 0<=j<len(lo) and lo[j] is not None:
                for k in ks: tab[k,lo[j]][N.get(sp,sp)]+=1
        for h in o['heals']:
            j=int(h[0]*5)
            if 0<=j<len(lo) and lo[j] is not None:
                for k in ks:
                    H[k,lo[j]]+=h[3]; HR[k,lo[j]]+=h[3]+h[4]
                    if h[1]==who[j]: HL[k,lo[j]]+=h[3]
    print('by the lowest living member (80%+, 60-80, 40-60, under 40), 7+ creatures;',KK)
    for b in range(4): print(BL[b],{k:(round(S[k,b]),'s loss',round(LS[k,b]/S[k,b]/1e3),'eff',round(H[k,b]/S[k,b]/1e3),'raw',round(HR[k,b]/S[k,b]/1e3),'on the lowest',round(HL[k,b]/S[k,b]/1e3)) for k in KK})
    names=[n for n,_ in sum((tab[k] for k in tab),collections.Counter()).most_common(20)]
    for n in names+['all']: print(f'{str(n):18s}',' | '.join('/'.join(f'{60*(tab[k,b][n] if n!="all" else sum(tab[k,b].values()))/max(1,S[k,b]):5.1f}' for k in KK) for b in range(4)))
