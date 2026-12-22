"""deaths.py NAME=DB:RUN ...: every death of a first pull with a throw 1234734 in its last 6 s: every hit, heal, own defensive, health, in its last 8 s."""
import sys,json;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)));from ours_throws import *
OWN={108271:'Astral',118038:'DbtS',1966:'Feint',5277:'Evasion',31224:'Cloak',22812:'Barkskin',61336:'SurvInst',22842:'FrenzReg',5487:'Bear',1307578:'Vessel',386208:'DefStance',23920:'SpellRefl',97462:'Rally',98008:'SLT',108280:'HTT',768:'Cat'}
for a in sys.argv[1:]:
    name,spec=a.split('=')
    for p in pulls(spec):
        for t,w in p['died']:
            if not any(x[1]==w and t-6<x[0]<=t+.3 for x in p['T']): continue
            g=next(k for k,v in p['role'].items() if v==w);print(f"\n{name} {p['party']} pull {p['nth']} {p['res']} {w} dies {t:.1f}; alive others {4-sum(x<t for x,_ in p['died'])}")
            ev=[]
            nm=p['who'][g]
            for tt,gg,f,y,x,yy,pl in p['c'].execute(f"select t,guid,feature,type,x,y,payload from event where run_id=? and t between ? and ? and (guid=? and (type in('taken','died','cast_verified','cast_unverified') or (type='aura')) or (feature='heal' and type='done' and payload like ?) or (type='cast_verified' and guid in({','.join(map(str,p['who']))})) ) order by t",(p['run'],p['o']+int((t-9)*1000),p['o']+int((t+.5)*1000),g,f'%"target":"{nm}"%')):
                d=json.loads(pl);s=(tt-p['o'])/1000-t
                if y=='taken': ev.append(f"   {s:5.1f} HIT {d['source'][:12]} {d['spell']} {d['health_removed']/d['max_hp']:.2f} abs {d['absorbed']/d['max_hp']:.2f} orig {d['original']/d['max_hp']:.2f} -> hp {d['hp']/d['max_hp']:.2f} {d['outcome']}")
                elif y=='done' and f=='heal':
                    amt=d.get('effective',d.get('amount',0)) or 0
                    if amt/d['target_max_hp']>.02 or d['spell'] in(8004,77472,1064): ev.append(f"   {s:5.1f} heal {d['spell']} by {p['role'].get(gg)} {amt/d['target_max_hp']:.2f} -> {d['target_hp']/d['target_max_hp']:.2f}")
                elif y=='aura' and d.get('spell') in OWN and gg==g: ev.append(f"   {s:5.1f} aura {OWN[d['spell']]} {d.get('state',d.get('what',''))} {d}"[:140])
                elif y.startswith('cast') and (gg==g or p['role'].get(gg)=='Healer'): ev.append(f"   {s:5.1f} cast {p['role'].get(gg)} {OWN.get(d['spell'],d['spell'])} -> {d.get('target','')}")
            print('\n'.join(ev))
