import sys; ARG=['49998']; sys.path.insert(0,'/tmp/ck/r')
exec(open('/tmp/ck/r/ess.py').read().split("def table(")[0].split("sys.path.insert(0,'/tmp/ck/r')")[1])
sp=m.Spells(r.master()[1])
print('LOG proc aura',[(round(r.fs(t),1),n) for t,n in zip(*reft(433899)) if 60<r.fs(t)<150])
print('LOG casts',[(round(r.fs(e['timestamp']),1),sp.name(e['abilityGameID'])) for e in r.events('Casts','Friendlies') if e.get('sourceID')==a and e['type']=='cast' and 74<r.fs(e['timestamp'])<142 and e['abilityGameID']!=1])
o=m.Ours('/tmp/ck/w1/be.sqlite')
for P in o.parties(24):
    g=[k for k,v in P.members.items() if v['spec']=='DeathKnight-Blood'][0]
    d=[t for t, in o.q('select t from member_aura where guid=? and run_id=? and spell=433925 and what=2 and t>=? order by t',g,P.run,P.start)][0]
    pb=[(round((t-d)/1000,1),w) for t,w in o.q('select t,what from member_aura where guid=? and run_id=? and spell=433899 and t between ? and ? order by t',g,P.run,d-45000,d+3000)]
    c=[(round((t-d)/1000),sp.name(s)) for t,s,*_ in m.dedupe_casts(m.our_casts(P,g,P.start,P.last)) if d-32000<=t<=d+12000]
    print(P.suffix,'drop at',round((d-P.start)/1000),'proc',pb,' '.join(f'{n[:9]}@{t}' for t,n in c))
