"""Damage a second by creatures alive, and by member, in the seconds of the ridge."""
import base,sec,json,collections as C,statistics as st
L=json.load(open(base.W+'logs.json'))
G={'blood22980036':[base.log('22980036')],'blood26968381':[base.log('26968381')]}
for d in('sg','sp'): G[d]=[S for S in base.keys(d) if not any(t<=S['to'] for t,g in S['dead'])]
def b(n): return '1-2' if n<3 else '3-5' if n<6 else '6-8' if n<9 else '9-11' if n<12 else '12+'
for k,SS in G.items():
    T=C.Counter();D=C.Counter();M=C.defaultdict(C.Counter);tot=0
    for S in SS:
        R=sec.seconds(S);o=S['from'];n=[r['n'] for r in R]
        for r in R:
            if r['n']: T[b(r['n'])]+=1;D[b(r['n'])]+=r['dmg']
            else: T['0']+=1
        for x in S['dealt']:
            i=int(x[0]-o)
            if 0<=i<len(n) and n[i]: M[S['members'][x[1]][1]][b(n[i])]+=x[5]
    N=len(SS);print(k,N,'seconds a side:',{q:round(T[q]/N,1) for q in('0','1-2','3-5','6-8','9-11','12+')},'M/s:',{q:round(D[q]/T[q]/1e6,2) for q in('1-2','3-5','6-8','9-11','12+') if T[q]})
    for s in M: print('    ',s,{q:round(M[s][q]/T[q]/1e3) for q in('1-2','3-5','6-8','9-11','12+') if T[q]})
    for a,e in((0,10),(10,20),(20,30),(30,45),(45,60),(60,90)):
        c=[r for S in SS for r in sec.seconds(S)[a:e]];print('    sec',a,e,'alive %.1f M/s %.2f'%(st.mean(r['n'] for r in c),st.mean(r['dmg'] for r in c)/1e6),end=';')
    print()
