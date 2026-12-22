"""second.py DIR DB:RUN SUFFIX FROM TO: second by second: every member's health %, yards to Nanea, healer's casts and heal amounts, casts of Nanea, totems alive, dealer dps"""
import sys,os,math,bisect
D=sys.argv.pop(1); sys.path.insert(0,D+'/r'); from heart import *
s,a,b=sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); P=party(s); T=P['T']
ev=[((t-T)/1e3,P['M'].get(g),f,ty,json.loads(p),x,y) for t,g,f,ty,p,x,y in c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and (guid in ({P['q']}) or feature='timeline') and t between ? and ? order by t,id",(r,T+a*1000-5000,T+b*1000))]
hp={};pos={};n2=[];tot={};ms=['Viad','Kuko','Tufl','Tret','Saed']; k=a; acc=C.Counter(); heals=C.Counter(); casts=[]; npc=[];dead=set();dmg=C.Counter()
def flush(t):
    print(f"{t:5.0f} "+' '.join((m[0:2]+(' dead' if m in dead else f"{hp.get(m,100):4.0f}")+(f"/{math.dist(pos[m],(4980,-4848)):2.0f}" if m in pos else '/ ?')) for m in ms)+' | taken '+' '.join(f"{a[0][:2]}:{ {1309931:'F',1247366:'Q',1247367:'P',1290205:'B',0:'m'}.get(a[1],a[1])}{v:.0f}" for a,v in dmg.items() if v>=5)+' | heal '+' '.join(f'{m[:2]}+{v:.0f}' for m,v in heals.items() if v>=3)+' | '+' '.join(casts)+' | '+' '.join(npc)+f" | totems {len(tot)} dps "+' '.join(f"{m[:2]}{v/1e3:.0f}" for m,v in acc.items()))
for t,m,f,ty,d,x,y in ev:
    while t>=k+1:
        if k>=a: flush(k)
        k+=1; acc.clear(); heals.clear(); casts.clear(); npc.clear(); dmg.clear()
    if m and x is not None: pos[m]=(x,y)
    if f=='damage' and ty=='taken' and d.get('max_hp'):
        hp[m]=100*d['hp']/d['max_hp']; dmg[(m,d['spell'])]+=100*(d['health_removed']+d['absorbed']+d.get('overkill',0))/d['max_hp']
        if d.get('source_entry')==272074: tot[d['source_guid']]=t
        if not d['health_removed']==0: hp[m]=max(0,100*(d['hp']-0)/d['max_hp'])
    elif f=='damage' and ty=='done' and d['target_entry']:
        acc[m]+=d['amount']
        if d['target_entry']==272074:
            tot[d['target_guid']]=t
            if d['killed']: tot.pop(d['target_guid'],None); npc.append('totem dead by '+m[:4])
    elif f=='damage' and ty=='white': acc[m]+=d.get('original',0)
    elif f=='heal' and ty=='done' and str(d['target_guid']).startswith('Player'):
        w=d['target'][:4]; hp[w]=d['target_hp_pct']; heals[w]+=100*d['effective']/d['target_max_hp']
    elif f=='rotation' and ty=='cast_verified' and m=='Kuko': casts.append(str(d['spell'])+('>'+d['target'][:2] if d.get('target') and d['target'][:4] in ms else ''))
    elif f=='cooldown' and ty=='cast' and m!='Kuko': casts.append(f"[{m[:2]} {d['spell']}]")
    elif f=='timeline' and ty=='enemy_cast_begin' and d['instance_id']==P['inst']: npc.append(f"{d['caster_entry']}:{d['spell']}")
    elif f=='death' and ty=='died': dead.add(m); npc.append(m+' DIED')
    elif f=='death' and ty=='revived': dead.discard(m); npc.append(m+' up')
flush(k)
