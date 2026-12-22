"""ways.py RUN..: the way lane's rows from each gather's begin to its stand +15 s: seconds under each answer, by whether the creature named
belongs to the gather (it fights the party before the stand +20 s), stands or patrols; and between gathers."""
from common import *
from stands import gathers
for run in sys.argv[1:]:
    D=load(run); T=C.defaultdict(lambda:[0,0.0]); E=C.Counter(); PH=C.defaultdict(lambda:[0,0.0]); det=C.Counter()
    for (R,s),P in D.items():
        ro=roles(P); Q=gathers(P); W=C.defaultdict(list); eng=C.defaultdict(list)
        for t,g,k,p,x,y in P['ev']:
            if k=='way.round': W[g].append((t,json.loads(p)))
            if k=='pull.engaged': d=json.loads(p); eng[d['spawn_id']].append(t)
        for g,v in W.items():
            for i,(t,d) in enumerate(v):
                if d['result'] not in('hold','back','round','trail'): 
                    E[d['result']]+=1; continue
                n=v[i+1][0] if i+1<len(v) else t; sec=min(15,(n-t)/1000)
                q=next((q for q in Q if q['b']<=t<=q['S']+15000),None)
                ph='gather' if q and t<=q['S'] else 'stand+15' if q else 'between'
                e=[u for u in eng[d['spawn_id']] if u>t]
                soon=e and (e[0]-t)/1000
                own='gather own' if q and e and e[0]<=q['S']+20000 else 'drawn in %s'%('30 s' if soon and soon<30 else 'later')
                T[ph,d['result'],'patrol' if d['patrol'] else 'stands',own][0]+=1; T[ph,d['result'],'patrol' if d['patrol'] else 'stands',own][1]+=sec
                PH[ph,d['result']][0]+=1; PH[ph,d['result']][1]+=sec
                if d['result'] in('hold','back'): det[d['spawn_id'],d['entry'],d['patrol'],ph]+=sec
    print('RUN',run,'ends',dict(E))
    for k,v in sorted(PH.items()): print('  ',k,v[0],round(v[1]),'s')
    for k,v in sorted(T.items(),key=lambda x:-x[1][1])[:22]: print('     ',k,v[0],round(v[1]),'s')
    print('   hold+back seconds by creature',[(k,round(v)) for k,v in det.most_common(14)])
