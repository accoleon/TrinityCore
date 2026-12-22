"""wave.py LABEL=DB:RUN...: the first stand of each party (its first hit with --hit), -15 to 75 s: which group cooldown was ready at 60 s, deaths, and per 5 s the medians over the parties of
the healing done (all members, effective), health lost and the lowest member but the tank. Group cooldowns come back after the event's own cooldown_ms (180 s without it)."""
import sqlite3,sys,json,collections,statistics as st
B=("Viadok","Kukokarn","Tuflashor","Tretrarrei","Saedraglia");CD={108280:"Healing Tide",98008:"Spirit Link"}
hit='--hit' in sys.argv;res={}
for a in [x for x in sys.argv[1:] if '=' in x]:
    lab,z=a.split('=');db,run=z.rsplit(':',1);c=sqlite3.connect(f"file:{db}?immutable=1",uri=True)
    nm={g:next(((b,n[len(b):]) for b in B if n.startswith(b)),None) for g,n in c.execute("select guid,name from bot")}
    P=collections.defaultdict(lambda: dict(t0=None,ev=[],last=0,first=None))
    for t,g,k,p in c.execute("""select t,guid,feature||'.'||type,payload from event where run_id=? and ((feature='damage' and type='taken') or (feature='heal' and type in('done','projection'))
      or (feature='pull' and type='chain' and payload like '%"result":"stand"%') or (feature='timeline' and type='group_cooldown')) order by t""",(int(run),)):
        if not nm.get(g): continue
        b,s=nm[g];D=P[s];D['last']=t;p=json.loads(p)
        if k=='pull.chain' and D['t0'] is None: D['t0']=t
        if k=='damage.taken' and p['source_entry'] and D['first'] is None: D['first']=t
        D['ev'].append((t,b,k,p))
    rows=[]
    print(f'## {lab}')
    for s,D in sorted(P.items()):
        t0=D['first'] if hit else D['t0']
        if t0 is None or s=='': continue
        H=collections.Counter();L=collections.Counter();low={};die=[];use={};first=None;hp={}
        for t,b,k,p in D['ev']:
            x=(t-t0)/1000
            if not -15<=x<75: continue
            i=int(x//5)
            if k=='heal.done': H[i]+=p['effective']/1e6
            elif k=='heal.projection':
                m=next((q for q in B if p['member'].startswith(q)),None)
                if m!='Viadok': low[i]=min(low.get(i,100),p['now_pct'])
            elif k=='damage.taken':
                L[i]+=p['health_removed']/1e6
                if p['max_hp'] and b!='Viadok': low[i]=min(low.get(i,100),100*p['hp']/p['max_hp'])
                if p['killed']: die.append(f"{b[:5]} {x:.0f}")
            elif k=='timeline.group_cooldown' and p['spell'] in CD: use[CD[p['spell']]]=x
        end=(D['last']-t0)/1000
        ready=[n for n in CD.values() if use.get(n,1e9)>60]
        print(f"{s}: recorded to {min(end,75):.0f} s | {', '.join(f'{n} {x:.1f}' for n,x in use.items()) or 'none used'} | ready at 60 s: {', '.join(ready) or 'none'} | deaths {die or 'none'} | lowest member but the tank 0-75 s {min([v for i,v in low.items() if i>=0] or [100]):.0f} | healing 0-60 s {sum(v for i,v in H.items() if 0<=i<12):.1f}M | lost {sum(v for i,v in L.items() if 0<=i<12):.1f}M")
        rows.append((H,L,low,end))
    res[lab]=rows
print("\nper 5 s, medians of the parties recorded that far: "+" | ".join(f"{l}: n, healing M, lost M, lowest" for l in res))
for i in range(-3,15):
    o=[]
    for l,rows in res.items():
        r=[q for q in rows if q[3]>=i*5+5]
        o.append(f"{len(r)} {st.median(q[0][i] for q in r):5.1f} {st.median(q[1][i] for q in r):5.1f} {st.median(q[2].get(i,100) for q in r):4.0f}" if r else "0")
    print(f"{i*5:3}..{i*5+5:<3} "+" | ".join(o))
