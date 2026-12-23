"""arm.py: our Holy Armaments: casts, gaps, refusals, and the seconds after which the row waited"""
import ev,collections as C,statistics as st
A=0;N=0
for P in ev.load():
    g=P['g']; end=max(e[0] for e in P['ev'] if e[2]=='damage'); cs=[];rf=C.Counter()
    for t,w,f,y,d,*_ in P['ev']:
        if w!=g or f!='rotation': continue
        if y in('cast_verified','cast_unverified') and d['spell'] in(432459,432472): cs.append((t,d['spell'],str(d.get('target'))[:4]))
        if y=='cast_refused' and d['spell']in('432459','432472'): rf[d['result']]+=1
    cd=[e[4].get('cooldown_ms') for e in P['ev'] if e[1]==g and e[2]=='metrics' and e[4].get('spell') in (432459,432472)]
    gaps=[b[0]-a[0] for a,b in zip(cs,cs[1:])]
    print(P['s'],len(cs),'in',round(end),'s',round(len(cs)/end*60,2),'/min gaps median',round(st.median(gaps),1),'min',sorted(round(x) for x in gaps)[:12],C.Counter((s,n) for _,s,n in cs),rf)
