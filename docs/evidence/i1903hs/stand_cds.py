"""stand_cds.py DB RUN [STANDS]: the healer's group cooldowns, Astral Shift and potions against the first stand of each of a party's first STANDS gathers.
A stacked pull has no stand row: its begin is the party's first damage taken. seconds from the stand | event line | party_incoming 6 s | health lost by the
party in the last 5 s, percent of a member summed | lowest member but the tank, tank"""
import sqlite3,sys,json,collections,statistics as st
db,run=sys.argv[1],int(sys.argv[2]); N=int(sys.argv[3]) if len(sys.argv)>3 else 3
c=sqlite3.connect(f"file:{db}?immutable=1",uri=True)
B=("Viadok","Kukokarn","Tuflashor","Tretrarrei","Saedraglia")
names={g:next(((b,n[len(b):]) for b in B if n.startswith(b)),(n,"?")) for g,n in c.execute("select guid,name from bot")}
SP={108280:"Healing Tide",98008:"Spirit Link",108271:"Astral Shift",114052:"Ascendance"}
P=collections.defaultdict(lambda: dict(hp=[],loss=[],cd=[],stand=[],die=[],att=[],inc=[]))
q="""select t,guid,feature||'.'||type,payload from event where run_id=? and ((feature='damage' and type='taken') or (feature='pull' and type='chain') or
(feature='cooldown' and type='cast') or (feature='consumable' and type='used') or (feature='heal' and type='projection') or (feature='timeline' and type='group_cooldown')) order by t"""
for t,g,k,p in c.execute(q,(run,)):
    p=json.loads(p); n=names.get(g)
    if not n: continue
    b,s=n; D=P[s]
    if k=='damage.taken':
        if p['max_hp']:
            D['hp'].append((t,b,100*p['hp']/p['max_hp']))
            D['loss'].append((t,b,100*p['health_removed']/p['max_hp']))
        if p['source_entry']: D['att'].append((t,p['source_guid']))
        if p['killed']: D['die'].append((t,b))
    elif k=='heal.projection':
        m=next((x for x in B if p['member'].startswith(x)),None); D['hp'].append((t,m,p['now_pct'])); D['inc'].append((t,p['party_incoming_6s_pct']))
    elif k=='pull.chain' and p['result']=='stand': D['stand'].append((t,p['chain'],p['fighting']))
    elif b=='Kukokarn' and k=='timeline.group_cooldown' and p['spell'] in SP: D['cd'].append((t,SP[p['spell']],'deadly %s'%p['members_deadly'])); D['inc'].append((t,p['party_incoming_6s_pct']))
    elif b=='Kukokarn' and k=='cooldown.cast' and p['spell'] in(108271,114052): D['cd'].append((t,SP[p['spell']],'line %s'%p['line']))
    elif b=='Kukokarn' and k=='consumable.used' and p['in_combat']: D['cd'].append((t,p['name'].replace('Concentrated Silvermoon ',''),''))
for s in sorted(q for q in P if q!='?'):
    D=P[s]; S=[];seen=set()
    for t,ch,f in D['stand']:
        if not S or t-S[-1][0]>60000: S.append((t,f'gather {ch} fighting {f}'))
    if D['att'] and not (S and S[0][0]-D['att'][0][0]<90000 or '--stands' in sys.argv): S.insert(0,(D['att'][0][0],'stacked/no stand: first hit'))
    for t0,lab in S[:N]:
        end=min([t0+75000]+[x[0] for x in S if x[0]>t0+1000])
        att=len({g for t,g in D['att'] if t0-5000<=t<=t0+20000})
        die=[f"{b[:5]} {(t-t0)/1000:.0f}" for t,b in D['die'] if t0-20000<=t<=end]
        print(f"== {s} {lab}, {att} creatures hit the party -5..20 s, deaths {die or 'none'}")
        for t,n,l in D['cd']:
            if not t0-25000<=t<=end: continue
            hp={}
            for u,b,v in D['hp']:
                if u<=t: hp[b]=v
            lost=sum(v for u,b,v in D['loss'] if t-5000<=u<=t); inc=[v for u,v in D['inc'] if u<=t+200][-1:]
            o=[v for b,v in hp.items() if b!='Viadok'] or [100]
            print(f"  {(t-t0)/1000:6.1f} {n:24} {l:12} incoming {inc[0] if inc else 0:5.0f} | lost {lost:4.0f} | lowest {min(o):3.0f} tank {hp.get('Viadok',100):3.0f} members<=70: {sum(v<=70 for v in hp.values())}")
