"""when the logged warrior's majors were ready again before her: Anger Management takes 1 s off Avatar and Colossus Smash per 20 Rage spent"""
exec(open('ref20.py').read().split("A=float")[0])
A=1301.3; cs=[]
for e in r.events('Casts','Friendlies',A-150,A+97):
    if e.get('sourceID')!=4 or e['type']!='cast': continue
    c=sum((x.get('cost') or 0) for x in e.get('classResources') or [] if x.get('type')==1)/10
    cs.append((r.fs(e['timestamp'])-A,e['abilityGameID'],c))
for name,i,cd in(('Avatar',107574,90),('Colossus Smash',167105,45)):
    us=[t for t,k,c in cs if k==i]
    for a,b in zip(us,us[1:]):
        left=cd; t=a; rdy=None
        for u,k,c in cs:
            if u<=a: continue
            left-=(u-t); t=u
            if left<=0: rdy=u+left; break
            left-=c/20
            if left<=0: rdy=u; break
        print(name,'cast',round(a,1),'ready again',rdy and round(rdy,1),'next cast',round(b,1),'held',rdy and round(b-rdy,1))
en=[e for e in r.events('DamageDone','Friendlies',A-60,A+3) if e['type']=='damage']
hit=C.defaultdict(list)
for e in en: hit[(e['targetID'],e.get('targetInstance'))].append((round(r.fs(e['timestamp'])-A,1),e.get('hitPoints')))
for k,v in hit.items(): print(k,'struck',v[0][0],'to',v[-1][0],'last health',v[-1][1],'n',len(v))
