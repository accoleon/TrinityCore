import sys,collections as C;sys.path.insert(0,'readers')
from mj import load
import json
# wd.py DIR party lo hi : deaths in window, last 8 s of hits
d,s,lo,hi=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
P=next(load(d,[s])); m=P['mem']
E=[e for e in P['ev'] if lo<=e[0]<=hi]
for e in E:
    if e[2]=='death' and e[3]=='died':
        print(f"== {e[0]:.1f} {m[e[1]]} killer {e[4].get('killer_name')} hpbefore {e[4].get('hp_before')} mana {e[4].get('mana_before')} max {e[4].get('bot_max_hp')}")
        for h in E:
            if h[1]==e[1] and h[2]=='damage' and h[3]=='taken' and e[0]-7<=h[0]<=e[0]+.05:
                q=h[4]
                if (q['health_removed'] or 0)+(q['absorbed'] or 0)<15000 and not q.get('killed'): continue
                print(f"   {h[0]:.2f} {q['source']}#{q['source_guid'][-5:]} sp{q['spell']} {q['kind']} dmg {q['damage']} rem {q['health_removed']} abs {q['absorbed']} over {q['overkill']} hp {q['hp']}/{q['max_hp']} {'KILL' if q.get('killed') else ''}")
            elif h[2]=='heal' and h[3]=='done' and h[4].get('target_guid')==e[1] and e[0]-7<=h[0]<=e[0] and h[4]['effective']>20000:
                print(f"   {h[0]:.2f}      heal {m[h[1]]} {h[4]['spell']} +{h[4]['effective']} -> {h[4]['target_hp_pct']}")
