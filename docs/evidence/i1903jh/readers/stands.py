"""stands.py RUN: each gather of the first 1100 s until its party's 12th route pull: begin, stand, members' yards from the tank at +0 +5 +10, damage a member took from creatures between begin and stand+5 (% of its health), deaths."""
from common import *
import statistics as st
def gathers(P):
    out=[];cur=None
    for t,g,k,p,x,y in P['ev']:
        if k=='pull.capacity':
            d=json.loads(p)
            if d.get('result')=='decide': cap=d
        if k!='pull.chain': continue
        d=json.loads(p)
        if d['result']=='begin': cur=dict(b=t,c=d['chain'],S=None); 
        elif d['result']=='stand' and cur and not cur['S']: cur['S']=t; cur['wait']=(d['wait_x'],d['wait_y']); cur['kind']=d['kind']; cur['fighting']=d['fighting']; cur['sec']=d['seconds']; cur['rp']=(cap or {}).get('route_pulls'); out.append(cur)
        elif d['result'] in('collapsed','end','members','gathered') and cur: cur.setdefault('end',(t,d['result']))
    return out
if __name__=='__main__':
    for run in sys.argv[1:]:
        D=load(run); A=C.defaultdict(list)
        for (R,s),P in D.items():
            ro=roles(P); G={v:g for g,v in ro.items()}
            dm=[(t,g,json.loads(p)) for t,g,k,p,x,y in P['ev'] if k=='damage.taken']; de=[(t,g) for t,g,k,p,x,y in P['ev'] if k=='death.died']
            for i,q in enumerate(gathers(P)):
                S=q['S']; o=[]
                for m in('heal','feral','arms','rogue'):
                    yd=[d2(at(P,G[m],S+a),at(P,G['tank'],S+a)) for a in(0,5000,10000)]
                    pre=sum(100*d['health_removed']/d['max_hp'] for t,g,d in dm if g==G[m] and q['b']<=t<=S+3000 and d.get('source_entry'))
                    dd=[round((t-S)/1000) for t,g in de if g==G[m] and q['b']<=t<=S+30000]
                    o.append(f"{m} {yd[0]:.0f}/{yd[1]:.0f}/{yd[2]:.0f} {pre:.0f}%{' DIED%+d'%dd[0] if dd else ''}")
                    A[i].append(yd)
                print(run,s,i,'chain',q['c'],'rp',q['rp'],'begin %.0f stand %.0f'%((q['b']-P['T0'])/1000,(S-P['T0'])/1000),'x%d'%q['fighting'],' | '.join(o))
        for i in sorted(A)[:8]: print(run,'gather',i,'n',len(A[i])//4,'median yd +0/+5/+10',[round(st.median([y[j] for y in A[i] if y[j]==y[j]]),1) for j in range(3)])
