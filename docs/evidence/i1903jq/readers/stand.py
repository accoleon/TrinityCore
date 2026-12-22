"""stand.py RUN.. - what standing in each ground would have cost a dealer: median hit, seconds between two hits of one member (up to 3 s), over the seconds the escape lasted; beside the damage not dealt
in the seconds without a strike of that escape (the member's mean damage a second in the fight)"""
import sys; from lib import *
for n in sys.argv[1:]:
    P=load(n)
    for lv in(20,24):
        H=C.defaultdict(list); I=C.defaultdict(list); E=C.defaultdict(lambda:[0,0.,0.,0.]); np=0; big=[]
        for p in P.values():
            if p['level']!=lv: continue
            np+=1; G=grid(p); act=set(G['act']); last={}
            for t,k,u,a,kd,sp in p['taken']:
                if k in MEL and kd!='melee' and a: 
                    H[sp].append(a)
                    if t-last.get((k,sp),-9)<=3: I[sp].append(t-last[k,sp])
                    last[k,sp]=t
            for k in MEL:
                hit=sorted(x[0] for x in p['dmg'] if x[1]==k); mean=sum(x[3] for x in p['dmg'] if x[1]==k)/max(1,len(act))
                rows=[(t,d) for t,kk,K,d in p['rows'] if kk==k and K=='avoid.hazard' and d.get('what') in('ground','front_arc','clear')]
                for (t,d),(t2,_) in zip(rows,rows[1:]):
                    if d['what']!='ground' or int(t) not in act: continue
                    ln=min(t2-t,20); i=bisect.bisect_left(hit,t); q=[x for x in hit[i:i+400] if x<=t+ln+15]; g=[b-a for a,b in zip([max(hit[i-1] if i else t,t-1)]+q,q)]
                    e=E[d.get('spell') or '?',d.get('spell_id')]; e[0]+=1; e[1]+=ln; e[2]+=mean*sum(x-1.5 for x in g if x>1.5)
        print(f'{n} +{lv}, a party: ground | escapes | s out of it | damage not dealt, M | hits seen, median hit k, s between two | damage standing would have cost, M')
        for (a,i),e in sorted(E.items(),key=lambda x:-x[1][2])[:9]:
            h=H.get(i); iv=st.median(I[i]) if I.get(i) else None
            print(f'  {a} {i} | {e[0]/np:.0f} | {e[1]/np:.0f} | {e[2]/np/1e6:.1f} | '+(f'{len(h)}, {st.median(h)/1e3:.0f}, {iv and round(iv,1)} | '+(f'{e[1]/np/max(iv,.5)*st.median(h)/1e6:.1f}' if iv else f'one hit an escape: {e[0]/np*st.median(h)/1e6:.1f}') if h else 'none | -'))
