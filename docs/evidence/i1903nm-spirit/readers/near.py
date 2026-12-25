exec(open('refs.py').read().split("for f in sorted")[0])
P=(4248.94,-5165.72)
import math
for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    d=json.load(open(f)); lv=d['mythic_level']; w=d.get('wcl') or {}
    if not w.get('report') or not d['pulls'] or lv<20: continue
    try: r=mc.resolve_ref(str(d['run_id']),cache); act,ab=r.master(); pl=r.players()
    except Exception as e: print(d['run_id'],lv,'NO',str(e)[:80]); continue
    b=[p for p in d['pulls'] if p['wow_encounter_id']==3207][0]
    best={}
    n=0
    for kind in('Casts','DamageTaken','Healing','DamageDone'):
        try: ev=r.events(kind,'Friendlies',check=False)
        except Exception: continue
        for e in ev:
            t=r.fs(e['timestamp'])
            if e.get('x') is None: continue
            ra=e.get('resourceActor'); a=e.get('sourceID') if ra==1 else e.get('targetID')
            if a not in pl: continue
            q=math.hypot(e['y']/100-P[0],-e['x']/100-P[1]); n+=1
            pr='tank' if pl[a]['role']=='tank' else 'member'
            if q<best.get(pr,(99,))[0]: best[pr]=(round(q,1),round(t),round(e['y']/100),round(-e['x']/100))
    print(d['run_id'],lv,'boss',round(b['fight_start_s']),round(b['fight_end_s']),best)
