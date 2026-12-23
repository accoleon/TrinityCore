"""logs' Hoardmonger: circles soaked per set and by whom; the boss's and the tank's places."""
import os
import sys,json,math,collections as C,statistics as S,pickle
sys.path[:0]=[os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../i1903mg/readers')]
import gaps as G; mpc=G.mpc
SP=lambda s:'Blood' if s.startswith('DeathKnight') else s.split('-')[-1]
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'); OUT=[]
for rid in ('26968381','26582959','26019547','26976463','27177711','27217303','27263458','27596246'):
    try: r=mpc.resolve_ref(rid,cache)
    except mpc.Fail:
        d=json.load(open(G.ROOT/f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json')); r=mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}",cache)
    pl=r.players(); end=r.fs(r.end_ms) if r.end_ms else 2400; act,ab=r.master(); dm=mpc.ref_player_damage(r,0,end)
    bid=None;ts=[]
    for g,v in dm.items():
        for x in v:
            if act[int(x[5].split('.')[0])].get('name')=='The Hoardmonger': ts.append(x[0]); bid=x[5]
    lo,hi=min(ts),max(ts)
    row=dict(run=rid,lo=lo,hi=hi,spec={g:SP(i['spec']) for g,i in pl.items()},pos={g:[q for q in r.positions().get(f'{g}.0',[]) if lo-5<=q[0]<=hi+5] for g in pl},bpos=[q for q in r.positions().get(bid,[]) if lo-5<=q[0]<=hi+5])
    for k in ('Debuffs','Buffs'):
        try: row[k]=[(r.fs(e['timestamp']),e['type'],e.get('sourceID'),e.get('targetID'),e['abilityGameID'],e.get('stack')) for e in r.events(k,'Friendlies',lo-1,hi+1,check=False) if e['abilityGameID'] in(1234846,1235405)]
        except Exception as e: print(rid,k,str(e)[:100])
    row['taken']=[(r.fs(e['timestamp']),e.get('targetID'),e.get('abilityGameID'),e.get('amount',0),e.get('absorbed',0),e.get('x'),e.get('y')) for e in r.events('DamageTaken','Friendlies',0,end,check=False) if e.get('targetID') in pl and lo<=r.fs(e['timestamp'])<=hi]
    row['bcast']=[(r.fs(e['timestamp']),e['type'],e['abilityGameID'],e.get('x'),e.get('y')) for hs in ('Enemies',) for e in r.events('Casts',hs,0,end,check=False) if lo-1<=r.fs(e['timestamp'])<=hi+1 and act.get(e.get('sourceID'),{}).get('name')=='The Hoardmonger']
    row['cast']=[(r.fs(e['timestamp']),e['sourceID'],e['type'],e['abilityGameID'],ab.get(e['abilityGameID'])) for e in r.events('Casts','Friendlies',0,end) if e.get('sourceID') in pl and lo<=r.fs(e['timestamp'])<=hi]
    print(rid,round(hi-lo),sorted(row['spec'].values()),len(row.get('Debuffs',[])),len(row['bcast']),row['bcast'][:3],len(row['bpos'])); OUT.append(row)
pickle.dump(OUT,open('logs.pkl','wb'))
