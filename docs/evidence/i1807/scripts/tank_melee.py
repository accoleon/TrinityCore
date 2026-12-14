#!/usr/bin/env python3
"""Nek'zali's melee on the tanks per pull from a slice's bots-events.sqlite: swings, landed, tank melee k/s; per tank
spec the outcomes, the swing before mitigation (estimated: post-taken-modifier damage / (versatility x taken auras)),
landed (damage + absorbed) / that swing, the part left after armor, armor. Usage: tank_melee.py <sqlite> <enc,enc,...>"""
import sqlite3,json,statistics as st,sys,collections
db=sys.argv[1]; encs=[int(x) for x in sys.argv[2].split(',')]
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
spec_names={73:'Warrior-Prot',104:'Druid-Guardian',250:'DK-Blood',66:'Paladin-Prot',268:'Monk-Brew',581:'DH-Veng'}
agg=collections.defaultdict(lambda: collections.defaultdict(list))
for enc in encs:
    o,e_,=c.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone()
    tanks={g:(n,s) for g,n,s in c.execute("select guid,name,spec from encounter_player where encounter=? and role='tank'",(enc,))}
    rows=c.execute("select t,guid,payload from event where subsystem='Combat' and feature='damage' and type='taken' and t between ? and ? and guid in (%s)"%','.join(map(str,tanks)),(o,e_)).fetchall()
    dur=(e_-o)/1000; landed=0; swings=0; taken=0; raws=[]
    for t,g,p in rows:
        p=json.loads(p)
        if p['source_entry']!=259927 or p['kind']!='melee': continue
        swings+=1
        sp=spec_names.get(tanks[g][1],tanks[g][1])
        a=agg[sp]; a['outcome'].append(p['outcome'])
        if p['outcome'] in ('normal','block','crit','crushing'):
            landed+=1
            post=p['clean']-p['blocked']+p['original']
            taken_aura=1.0
            for kv in filter(None,p.get('taken_auras','').split(',')):
                taken_aura*=1+int(kv.split(':')[1])/100
            raw=post/((1-p['vers_dr']/100)*taken_aura) if post else 0
            tk=p['damage']+p['absorbed']; taken+=tk
            a['raw'].append(raw); a['frac'].append(tk/raw if raw else 0); a['armor_frac'].append(p['original']/post if post else 0)
            a['block'].append(p['blocked']/p['original'] if p['original'] else 0)
            a['bonus'].append((1-p['vers_dr']/100)*taken_aura); a['armor'].append(p['armor'])
            a['absorbed_frac'].append(p['absorbed']/tk if tk else 0)
    print(enc,'dur',round(dur,1),'swings',swings,'landed',landed,'swings/s',round(swings/dur,3),'tank melee k/s',round(taken/dur/1000,1))
for sp,a in agg.items():
    oc=collections.Counter(a['outcome']); n=len(a['outcome'])
    print(sp,'swings',n,{k:round(v/n,3) for k,v in oc.items()},'raw med',int(st.median(a['raw'])),'frac med',round(st.median(a['frac']),3),'mean',round(st.mean(a['frac']),3),'armor-left med',round(st.median(a['armor_frac']),3),'taken-bonus med',round(st.median(a['bonus']),3),'armor med',int(st.median(a['armor'])),'max',max(a['armor']))
