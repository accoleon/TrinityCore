"""offroute.py: creatures the route leaves out that each party fights before Sentinel of Winter (or its end): seconds with only such creatures (and their summons) alive, their health, by group of spawns; the reference's creatures"""
import budget as B, collections as C, json, statistics as st
GR={'offerings: Spirit 518':{11000518},'offerings: Spirit 541':{11000541},'offerings: Spirit 565':{11000565},'offerings: Spirit 593':{11000593},'offerings: Matriarchs 519 532':{11000519,11000532,11000501,11000537,11000517},'offerings: Strikers 540, 549':{11000540,11000549,11000550,11000547},'offerings: pack at 479':{11000566,11000553,11000558},'way to 13: Strikers 579-585':{11000579,11000580,11000585},'way to 18: pack 031-035':set(range(12195031,12195036)),'way to 18: pack 022-024':{12195022,12195023,12195024},'way to 18: 039 040':{12195039,12195040}}
if __name__=='__main__':
    PS=B.load(); T=C.defaultdict(lambda:C.defaultdict(list)); c=B.sqlite3.connect(f'file:{B.DB}?mode=ro',uri=True)
    for P in PS:
        end=int(P['B'][6] if P['raw'][6] else P['n']); sp=dict(c.execute("select json_extract(payload,'$.guid'),json_extract(payload,'$.spawn_id') from event where run_id=? and feature='pull' and type='engaged' and json_extract(payload,'$.instance_id')=?",(B.RUN,P['inst'])))
        on=[0]*(end+2); off=C.defaultdict(set); hp=C.Counter()
        for a,b,u,e in P['L']:
            if e in B.SUM or P['hp'][u]<1e6 or e==B.HB: 
                if e==B.HB:
                    for s in range(int(a),min(end,int(b))+1): on[s]+=1
                continue
            s0=sp.get(u); g=next((k for k,v in GR.items() if s0 in v),None if s0 in B.ROUTE else 'other')
            for s in range(int(a),min(end,int(b))+1):
                if g: off[g].add(s)
                else: on[s]+=1
        only=set()
        for g,S in off.items(): v={s for s in S if s<end and not on[s]}; T[P['lv']][g].append(len(v)); only|=v
        T[P['lv']]['all'].append(len(only)); print(P['s'],P['lv'],'to',end,'s only off-route alive',len(only),{g:len([s for s in S if not on[s]]) for g,S in sorted(off.items(),key=lambda x:-len(x[1]))})
    for lv in T:
        print(f'\n+{lv}: seconds with only that group alive: parties, sum over the six')
        for g,v in sorted(T[lv].items(),key=lambda x:-sum(x[1])): print(f'  {g:<34}{len([x for x in v if x])} parties {sum(v)} s')
