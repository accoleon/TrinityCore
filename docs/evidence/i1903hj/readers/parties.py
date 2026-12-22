"""parties.py PKL... : damage a second (M) of the Arms Warrior and the Outlaw Rogue, 0-40 s after the first stand, in each party; the same over the seconds in which the party strikes 7 or more creatures
(distinct creatures struck within 1.5 s); creatures struck a second (median); deaths of the party are not removed"""
import sys,pickle,statistics as st
for f in sys.argv[1:]:
    S=pickle.load(open(f,'rb')); T={}
    for k,s in S.items():
        if k=='ref' and f!=sys.argv[1]: continue
        r=[]
        for sp in('Arms','Outlaw'):
            g=[q for q,v in s['who'].items() if v==sp]
            if not g: continue
            g=g[0]
            n=[len({d[3] for d in s['D'] if t-1<=d[0]<t+2}) for t in range(40)]
            dm=[sum(d[4] for d in s['D'] if d[1]==g and t<=d[0]<t+1) for t in range(40)]
            big=[x for x,m in zip(dm,n) if m>=7]; act=[x for x,m in zip(dm,n) if m]
            r+=[sum(act)/len(act)/1e6,(sum(big)/len(big)/1e6 if big else None),len(big),st.median(n)]
        T[k]=r
    print(f.split('/')[-1],'  party | Arms all, 7+ creatures, seconds with 7+, creatures | Outlaw the same')
    for k,r in T.items(): print('  ',k,[round(x,2) if x is not None else None for x in r])
    O=[r for k,r in T.items() if k!='ref' and not k.startswith('t')]
    m=lambda i:round(st.median([r[i] for r in O if r[i] is not None] or [0]),2)
    print('   +24 median of %d'%len(O),[m(i) for i in range(8)],'lowest Arms %.2f Outlaw %.2f'%(min(r[0] for r in O),min(r[4] for r in O)))
