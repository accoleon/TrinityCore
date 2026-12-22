"""waitlag.py RUN..: each gather with a Party stand: how far the shared wait point lies behind the tank over the seconds begin..regroup (mean), its moves, the members' mean yards from the tank at the regroup"""
from common import *; from stands import gathers
import statistics as st
for run in sys.argv[1:]:
    A=[]
    for (R,s),P in load(run).items():
        ro=roles(P); G={v:g for g,v in ro.items()}
        for i,q in enumerate(gathers(P)):
            if not q.get('S'): continue
            w=at(P,G['tank'],q['b']); wp=w; mv=0; far=0; rg=q['S']; kind=None; ev=[]
            for t,g,k,p,x,y in P['ev']:
                if q['b']<=t<=q['S'] and k=='pull.chain':
                    d=json.loads(p); ev.append((t,d))
            j=0
            for t,d in ev:
                if d['result']=='regroup': rg=min(rg,t)
                if d['result']=='stand': kind=d.get('kind')
            if kind!='party': continue
            for t in range(q['b'],rg,1000):
                while j<len(ev) and ev[j][0]<=t:
                    if ev[j][1]['result']=='party_approach': wp=(ev[j][1]['x'],ev[j][1]['y']); mv+=1
                    j+=1
                far+=d2(at(P,G['tank'],t),wp)>45
            A.append((far,s,i,q.get('rp'),(rg-q['b'])//1000,mv,round(st.mean(d2(at(P,G[m],q['S']),at(P,G['tank'],q['S'])) for m in('heal','feral','arms','rogue') if at(P,G[m],q['S'])))))
    A.sort(key=lambda z:-z[0]); print(run,'party gathers',len(A),'seconds the wait point lies >45 yd behind the tank',sum(a[0] for a in A)); 
    for a in A[:9]: print('   s>45',a[0],a[1:4],'of',a[4],'moves',a[5],'members yd at stand',a[6])
