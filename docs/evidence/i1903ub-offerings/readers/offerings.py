"""offerings.py LOG...: who gathers and places which offering when, to The Hoardmonger's first blow. Berries and apples are cast events
(1239001, 1239300); a salmon pool leaves none, so the members nearest a pool and the longest silence of a member's casts there stand for it."""
from track import *
for rid in sys.argv[1:]:
    try: r=ref(rid); act,sp=r.master(); pl=r.players(); tr=m.cor.tracks(r)
    except Exception as e: print(rid,'ERR',str(e)[:90]); continue
    boss=min((r.fs(e['timestamp']) for e in r.events('DamageDone','Friendlies',check=False) if act.get(e.get('targetID'),{}).get('name')=='The Hoardmonger'),default=0)
    def at(p,t):
        s=[q for q in tr.get(p,[]) if abs(q[0]-t)<8]
        return min(s,key=lambda q:abs(q[0]-t)) if s else None
    out=[]
    for k in('Casts','Debuffs'):
        for e in r.events(k,'Friendlies',check=False):
            t=r.fs(e['timestamp']); a=e.get('abilityGameID')
            if t>boss+5: continue
            who=e.get('sourceID') if k=='Casts' else e.get('targetID')
            if who not in pl: continue
            if a in(1239001,1239300) and e['type'] in('begincast','cast') or a==1239428 and e['type']=='applydebuff':
                q=at(who,t); n=''
                if q: d,b=min((math.hypot(q[1]-x,q[2]-y),b) for b,(x,y) in O.items()); n=f"{b} {d:.0f}yd(seen {q[0]-t:+.0f}s)"
                out.append((t,f"{t:.0f} {pl[who]['spec'][:12]} {e['type'][:5]} {sp.get(a)} {n}"))
            if a==1239490 and e['type']=='cast': out.append((t,f"{t:.0f} {pl[who]['spec'][:12]} PLACE"))
    print(f"== {rid} boss {boss:.0f}: "+'; '.join(x for _,x in sorted(out)))
    for pool in('salmon458','salmon498','berry480','barrel479'):
        x,y=O[pool]; near=[]
        for p,s in tr.items():
            v=[(math.hypot(q[1]-x,q[2]-y),q[0]) for q in s if q[0]<boss]
            if v:
                d,t=min(v)
                if d<16: near.append(f"{pl[p]['spec'][:9]} {d:.0f}yd at {t:.0f}")
        print('     ',pool,', '.join(near))
