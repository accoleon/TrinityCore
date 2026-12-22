"""refspell.py FROM TO SPELL..: the reference's rows of the given spells: casts begun and done, hits (who, raw, amount), interrupts, and who was near"""
import sys
from refmat import *
r=ref('26582959'); act,ab=r.master(); pl=r.players(); a,b=float(sys.argv[1]),float(sys.argv[2]); S=set(map(int,sys.argv[3:])); spec={g:i['spec'].split('-')[-1][:6] for g,i in pl.items()}
n=lambda g:spec.get(g) or act.get(g,{}).get('name','?')
for kind,side in (('Casts','Enemies'),('DamageTaken','Friendlies'),('Interrupts','Friendlies'),('Debuffs','Friendlies')):
    try: ev=list(r.events(kind,side,a,b,check=False))
    except Exception as x: print(kind,side,'not cached',x); continue
    print('---',kind)
    for e in ev:
        s=e.get('abilityGameID'); x=e.get('extraAbilityGameID')
        if s not in S and x not in S: continue
        print(f"{r.fs(e['timestamp']):7.1f} {e['type']:<12} {s} {x or ''} {n(e.get('sourceID'))}#{e.get('sourceInstance') or 0} -> {n(e.get('targetID'))} raw {e.get('unmitigatedAmount',0)/1e3:.0f} amt {e.get('amount',0)/1e3:.0f} abs {e.get('absorbed',0)/1e3:.0f} hit {e.get('hitType','')} hp {e.get('hitPoints','')}/{e.get('maxHitPoints','')} at {(round(e['y']/100),round(-e['x']/100)) if e.get('x') is not None else ''}")
