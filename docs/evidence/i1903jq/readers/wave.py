"""wave.py RUN.. - from the key's start to The Hoardmonger's first strike (a party that never got there: to the end of its read, marked -): a line a party and the median of each run and level"""
import sys; from lib import *
print('run lv party | s to the boss | s of trash fight | struck a dealer | alive | s with 1-3 alive | dealer s with nothing struck | party M/s in combat | deaths | wipes')
for n in sys.argv[1:]:
    P=load(n)
    for lv in(20,24):
        T=[]
        for s,p in sorted(P.items()):
            if p['level']!=lv: continue
            end=p['end'] or max(x[0] for x in p['dmg']); G=grid(p,end); a=G['act']; L=[(k,x) for k in MEL for x in a if not G['dead'](k,x)]
            d=sorted(t for t,k,K,_ in p['rows'] if K=='death.died' and t<end); w=0; al=C.Counter()
            v=sorted((t0,t1) for k in p['dead'] for t0,t1 in p['dead'][k] if t0<end); w=sum(1 for i,(t0,t1) in enumerate(v) if sum(b<=t0<c for b,c in v)==5)
            T.append((p['end'] or 9999,len(a),st.mean(len(G['S'][k][x]) for k,x in L),st.mean(len(G['A'][x]) for x in a),sum(0<len(G['A'][x])<=3 for x in a),sum(not G['S'][k][x] for k,x in L),sum(sum(G['D'][k][x] for k in G['D']) for x in a)/len(a)/1e6,len(d),w))
            print(n,lv,s,'| '+' | '.join(f'{x:.2f}' if isinstance(x,float) and x<100 else ('-' if x==9999 else f'{x:.0f}') for x in T[-1]))
        if T: print(f'{n} +{lv} median of {len(T)} | '+' | '.join((lambda m: f'{m:.2f}' if j in(2,3,6) else f'{m:.0f}')(st.median(x[j] for x in T)) for j in range(9)),'| deaths',sum(x[7] for x in T),'wipes',sum(x[8] for x in T))
