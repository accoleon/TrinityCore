"""ground.py RUN - the dealers' escapes on trash by ground: episodes, seconds from the row to the clear, how many first spots lay in reach of the target (else every spot in reach was refused: `hold_relaxed`), seconds
struck nothing during and after it, and what the ground's own rows took (share of health a second hit)"""
import sys; from lib import *
P=load(sys.argv[1])
for lv in(20,24):
    E=C.defaultdict(lambda:[0,0.,0,0,0,[],[]]); n=0; dmg=C.defaultdict(list)
    for p in P.values():
        if p['level']!=lv: continue
        n+=1; G=grid(p); act=set(G['act'])
        for s,k,u,a,kd,sp in p['taken']:
            if k in MEL and kd!='melee': dmg[sp].append(a)
        for k in MEL:
            hit=sorted(x[0] for x in p['dmg'] if x[1]==k)
            rows=[(t,d) for t,kk,K,d in p['rows'] if kk==k and K=='avoid.hazard' and d.get('what') in('ground','front_arc','clear')]
            for (t,d),(t2,d2) in zip(rows,rows[1:]):
                if d['what']=='clear' or int(t) not in act: continue
                e=E[d.get('spell') or d.get('source'),d['what'],d.get('spell_id')]; ln=min(t2-t,20); e[0]+=1; e[1]+=ln; e[2]+=not d.get('hold_relaxed'); e[3]+=d.get('close')in('victim','pack')
                i=bisect.bisect_left(hit,t); prev=hit[i-1] if i else t; q=[x for x in hit[i:i+400] if x<=t+ln+15]; g=[b-a for a,b in zip([max(prev,t-1)]+q,q)]
                e[4]+=sum(x-1.5 for x in g if x>1.5); 
                after=[x for x in q if x>=t+ln]
                if after and d2['what']=='clear': e[5].append(after[0]-t-ln)
    print(f'\n{sys.argv[1]} +{lv}, a party: spell, kind | episodes | s from the row to the next | first spot in reach | s without a strike beyond 1.5 s | median s from the clear to the next strike')
    for q,e in sorted(E.items(),key=lambda x:-x[1][4])[:12]: print(f'  {q[0]} {q[1]} | {e[0]/n:.1f} | {e[1]/n:.0f} | {e[2]/e[0]:.2f} | {e[4]/n:.0f} | {st.median(e[5]) if e[5] else 0:.1f}')
    print('  all:',round(sum(e[0] for e in E.values())/n),'episodes,',round(sum(e[4] for e in E.values())/n),'s without a strike a party, three dealers')
