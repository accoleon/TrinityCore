"""majors.py: every use of a major cooldown in a key: the seconds since the last one, creatures alive (boss included) and party's member damage in the 20 s after, how long the fight went on; time the cooldown stood ready"""
import collections as C,sys,statistics as st
from gap import S,tot
CD={('Arms',107574):'Avatar',('Elemental',114050):'Ascendance',('Subtlety',121471):'Blades',('Blood',49028):'DRW',('Holy',31884):'Wings'}
def uses(s,q,x):
    out=[]
    for t,y in s.s['c'].get(q,()):
        if y==x and (not out or t-out[-1]>8): out.append(t)
    return out
if __name__=='__main__':
    for (q,x),nm in CD.items():
        print('##',nm)
        for k in ['26968381','22980036']+sorted(k for k in S if k[:2]=='rg'):
            s=S[k]; T=tot(s); u=uses(s,q,x); al=lambda t:len([g for g in s.alive.get(int(t),()) if T[g]>1e6])
            m=[]
            for t in u:
                v=[al(i) for i in range(int(t),int(t)+20)]; m.append(('B' if s.inboss[int(t)] else '')+'%.0f'%(sum(v)/20))
            gaps=[round(b-a) for a,b in zip(u,u[1:])]
            fb=[i for i in range(s.n) if s.fight[i]]
            print('  %-9s n %2d  per 100 s fight %.2f | min gap %s median %s'%(k,len(u),100*len(u)/len(fb),min(gaps,default=0),st.median(gaps) if gaps else 0),'mean alive in 20 s: %.1f'%(sum(float(a.strip('B')) for a in m)/max(1,len(m))),' '.join('%d:%s'%(t,a) for t,a in zip(u,m)))
