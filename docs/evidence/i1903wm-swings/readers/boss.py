"""boss.py JSON...: Raging Squall 1235641 and Echoing Maul 1242887: hits by victim, pairs on one member and their distance in time, size as share of maximum health."""
import sys,json,collections,statistics as st
G=collections.defaultdict(list)
for f in sys.argv[1:]:
    K=json.load(open(f)); G['logs' if K['side']=='log' else 'ours'].append(K)
for side,Ks in G.items():
    for sp,nm in ((1235641,'Raging Squall'),(1235635,'Raging Squall impact'),(1242887,'Echoing Maul')):
        n=0;role=collections.Counter();pair=[];sh=[];keys=0;cl=[];im=0
        for K in Ks:
            v=[h for h in K['hits'] if h[3]==sp]; keys+=bool(v); by=collections.defaultdict(list); n+=len(v)
            for h in v:
                role[K['players'][str(h[4])][0]]+=1; by[h[4]].append(h); im+=h[7]=='immune'
                if h[8]: sh.append(h[5]/h[8])
            for w,x in by.items():
                for a,b in zip(x,x[1:]):
                    if b[0]-a[0]<=6: pair.append((round(b[0]-a[0],2),K['key'],a[0],K['players'][str(w)][0],K['players'][str(w)][1],a[2]==b[2],round((a[5]+b[5])/(a[8] or b[8] or 1),2)))
        print(side,nm,sp,'hits',n,'a key',round(n/len(Ks),2),dict(role),'immune',im,'share median',round(st.median(sh),2) if sh else None,'max',round(max(sh),2) if sh else None)
        C=collections.Counter('same instant' if p[0]<=.1 else '<=1 s' if p[0]<=1 else '1-6 s' for p in pair); print('    pairs on one member',dict(C)); 
        for p in sorted(pair)[:14]: print('      ',p)
