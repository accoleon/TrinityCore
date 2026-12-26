"""The wave's checks. check.py DB:RUN Server.log
Per key: Spectral Slash strikes (Server.log) and ticks (1255577, a stack of 12 s that ticks every 2 s), strikes on one member less than 3 s apart, deaths with the last 6 s of damage;
members struck by Pulverize 1240280 with whether a Tomb still held them; dispel orders of a deadly aura: refusals and the time from issue to cast; the freeing casts that waited; stays at a prison."""
import json,re,sqlite3,sys,statistics as st
from collections import Counter,defaultdict as D
p,run=sys.argv[1].rsplit(':',1); run=int(run); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True)
S=D(list); leaps=D(list)
for l in open(sys.argv[2],errors='replace'):
    m=re.search(r'\[(\d+)\] i(\d+) (.*)',l)
    if m and 'Spectral Slash 1255577 on' in m[3]: S[int(m[2])].append((int(m[1]),re.search(r'on (\S+) at',m[3])[1]))
tot=Counter(); waits=D(list); disp=[]
for k,i,s,rt in c.execute('select id,instance_id,started_ms,route from keystone_run where run_id=? order by instance_id',(run,)).fetchall():
    M={g:(n,sp,ro) for g,n,sp,ro in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
    q=lambda sql,*x:c.execute(sql,(run,i,*x)).fetchall()
    key=[n for n,_,r in M.values() if r=='tank'][0][-3:]
    last={}; twice=0
    for t,n in S[i]:
        twice+=n in last and t-last[n]<3000; last[n]=t
    ticks=q('select t,guid from damage_taken where run_id=? and instance_id=? and spell=1255577')
    ev=q("select t,guid,type,payload from event_row where run_id=? and instance_id=? and type in ('prison_pick','root_order','root_free','hazard','order','blow_heal','dispel_cast') order by id")
    stay=[(round((t-s)/1000,1),M[g][1],json.loads(pl).get('to_yd')) for t,g,ty,pl in ev if ty=='hazard' and 'stay_for_prison' in pl]
    op={}
    for t,g,ty,pl in ev:
        if ty in('root_order','root_free'):
            d=json.loads(pl); a=(g,d['name'])
            if ty=='root_order': op[a]=t
            elif a in op: waits[d['name']].append(t-op.pop(a))
    iss={}; ref=[]
    for t,g,ty,pl in ev:
        if ty!='order': continue
        d=json.loads(pl)
        if d.get('kind')!='dispel': continue
        if d['state']=='issued': iss[d['order_id']]=(t,d)
        elif d['order_id'] in iss:
            if d['state']=='refused': ref.append((round((t-s)/1000,1),M[g][1],d['reason'],d.get('spell_name'),round(iss[d['order_id']][1].get('loss_pct') or 0)))
            if d['state']=='fired': disp.append((t-iss[d['order_id']][0],iss[d['order_id']][1].get('loss_pct') or 0))
    print(f'{key} i{i} {rt}: slash strikes {len(S[i])}, on one member within 3 s {twice}, ticks {len(ticks)} | stays at a prison {len(stay)}, after a walk {[x for x in stay if x[2]]} | dispel orders refused {ref}')
    tot['strikes']+=len(S[i]); tot['ticks']+=len(ticks); tot['twice']+=twice
    for t,g in q('select t,guid from damage_taken where run_id=? and instance_id=? and killed=1 order by t'):
        top=q('select spell,sum(health_removed) from damage_taken where run_id=? and instance_id=? and guid=? and t between ? and ? group by 1 order by 2 desc limit 4',g,t-6000,t)
        lastsp=q('select spell from damage_taken where run_id=? and instance_id=? and guid=? and killed=1 and t=?',g,t)[0][0]
        pos=c.execute('select x/100,y/100 from member_sample where run_id=? and guid=? and t<=? order by t desc limit 1',(run,g,t)).fetchone()
        place='Nalorakk' if pos and pos[0]>4940 and -4900<pos[1]<-4790 else ''
        print('   DEATH %.1f'%((t-s)/1000),M.get(g,(g,'?'))[1],place,pos,'by',lastsp,'last 6 s',[(sp,round(v/1e3)) for sp,v in top])
    for t,g,k1 in q('select t,guid,killed from damage_taken where run_id=? and instance_id=? and spell=1240280'):
        tot['pulverize']+=1; print('   Pulverize %.1f'%((t-s)/1000),M.get(g,(g,'?'))[1],'killed' if k1 else '')
print(dict(tot))
for n,l in waits.items(): l.sort(); print('freeing cast',n,len(l),'median',l[len(l)//2],'p90',l[int(len(l)*.9)],'max',l[-1])
for lo,hi in((0,100),(100,1e9)):
    l=sorted(x for x,p in disp if lo<=p<hi)
    if l: print(f'dispel issued to fired, loss {lo}..{hi:.0f} pct:',len(l),'median',l[len(l)//2],'p90',l[int(len(l)*.9)],'over 1 s',sum(x>1000 for x in l),'max',l[-1])
