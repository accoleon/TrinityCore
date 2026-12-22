"""lows.py NAME=FILES,...: bellows with no raid cooldown (cast 9 s before to 3 s after): each member's lowest health in the 11 s after, sorted; the damage and healing a member of its maximum; deaths."""
import pickle,sys,statistics as st
for a in sys.argv[1:]:
    nm,fs=a.split('=');P=[p for f in fs.split(',') for p in pickle.load(open(f,'rb'))]
    for n in(2,4,5,6,7):
      for cov in(0,1):
        L={};N=0;Dm={};D=0
        for p in P:
            if len(p['bel'])<n: continue
            b=p['bel'][n-1]
            if any(b-9<x<b+3 for x,s,k in p['raid'] if k!='Ascendance')!=bool(cov): continue
            N+=1;D+=sum(b<=x<b+11 for x,_ in p['died'])
            for s in p['M']:
                if s=='Tank' or any(x<b for x,m in p['died'] if m==s): continue
                e=[q for q in p['taken'] if q[1]==s and b-.1<=q[0]<b+11]
                if e: L.setdefault(s,[]).append(min(q[6] for q in e));Dm.setdefault(s,[]).append(sum(q[4] for q in e))
        if N: print(f"{nm} bellow {n} {'raid' if cov else 'none'} n {N} dead {D} "+' '.join(f"{s} low {' '.join(f'{v:.2f}' for v in sorted(L[s])[:5])} med {st.median(L[s]):.2f} takes {st.median(Dm[s]):.2f}" for s in L))
