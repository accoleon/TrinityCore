import json,collections,statistics as st
d=json.load(open('/tmp/i1712ar/ref-all.json'))
ev=[e for e in d['kills'][0]['events'] if e['source'].startswith('DeathKnight-Unholy')]
keys=collections.Counter(k for e in ev for k in e); print(keys)
TR={55090:'SS',433895:'VS',1277016:'PutStrike',390220:'PutExpl',458128:'Scythe',212739:'Epid'}
last={} # (target,plague)->(t,amount)
app={}  # (target,plague)->apply t
rows=collections.defaultdict(list)
for i,e in enumerate(ev):
    a=e.get('ability');t=e['t_s'];tg=e.get('target')
    if e['type'] in('applydebuff','refreshdebuff') and a in(191587,1240996): app[(tg,a)]=t
    if e['type']=='damage' and a in(191587,1240996): last[(tg,a)]=(t,e['amount'],e.get('hitType'))
    if e['type']=='damage' and a in(1241167,1241171):
        pl=191587 if a==1241167 else 1240996
        trig=[TR[x['ability']] for x in ev if abs(x['t_s']-t)<0.06 and x['type']=='damage' and x.get('ability') in TR and x.get('target')==tg]
        trig2=[TR[x['ability']] for x in ev if abs(x['t_s']-t)<0.06 and x['type']=='damage' and x.get('ability') in TR]
        lt=last.get((tg,pl))
        rows[(a,tuple(sorted(set(trig))) or ('other:'+','.join(sorted(set(trig2))),))].append((t,e['amount'],e.get('hitType'),lt[1] if lt else None, t-app.get((tg,pl),0)))
for k,v in sorted(rows.items()):
    r=[x[1]/x[3] for x in v if x[3]]
    print(k,len(v),'median amt',st.median(x[1] for x in v),'ratio to last tick median %.2f mean %.2f'%(st.median(r),st.mean(r)) if r else '')
    print('   ',[(round(x[0]),x[1],x[2],x[3]) for x in v][:14])
