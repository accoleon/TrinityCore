# route pull 27 (Avatar of Determination, Glacial Revenant, Terra Rumbler) until they are dead: per run
import pickle,json,statistics as S,collections as C
E3=(241869,241876,241911); SP={12195084,12195085,12195086}
for s in('qr','qz','rg'):
    for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
        P=pickle.load(open(f'{s}/{k}.pkl','rb')); mem=P['mem']; EV=P['ev']
        g=set()
        for e in EV:
            if e[2]=='pull' and e[3]=='engaged' and e[4].get('spawn_id') in SP: g.add(e[4].get('creature_guid') or e[4].get('guid') or e[4].get('target_guid'))
        dec=[(e[0],e[4]) for e in EV if e[2]=='pull' and e[3]=='capacity' and e[4].get('result')=='decide' and '27.0' in str(e[4].get('route_pulls'))]
        if not dec: continue
        t0,d=dec[-1]; last={}
        for e in EV:
            if e[2]=='damage' and e[3]=='done' and t0<e[0]<t0+400 and e[4].get('target_entry') in E3: last[e[4]['target_guid']]=e[0]
        hits=[x for x in last.values()]
        if not hits: continue
        t1=max(hits); dm=C.Counter()
        for e in EV:
            if e[2]=='damage' and e[3]=='done' and t0<=e[0]<=t1: dm[e[4].get('target_entry')]+=e[4]['amount']
        n=t1-t0; kicks=C.Counter(mem.get(e[1]) for e in EV if t0<e[0]<t1 and e[3]=='kick' or (e[2]=='rotation' and e[3]=='interrupt' and t0<e[0]<t1))
        dd=[(round(e[0]-t0),mem.get(e[1])) for e in EV if e[2]=='death' and e[3]=='died' and t0<e[0]<t1]
        print(f"{s+k} at {t0:.0f} beside {d['beside']} chance {d['proj_death_chance']:.2f} group cooldowns ready {d['group_ready']:.2f} burst {d['burst_ready']:.2f} projected {d['proj_kill_s']} s, real {n:.0f} s; party {sum(dm.values())/n/1e6:.2f}M/s, tombs {dm[246591]/max(1,sum(dm.values())):.2f} of it; interrupts {dict(kicks)}; died {dd}")
