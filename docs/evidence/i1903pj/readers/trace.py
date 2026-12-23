# every spell of strikes on non-tanks whose blow share, w/ creature-centric history: usage set key t0 t1 [entry substr]
import pickle,sys,collections as C
s,k,t0,t1=sys.argv[1:5]; t0=float(t0);t1=float(t1); who=sys.argv[5] if len(sys.argv)>5 else ''
P=pickle.load(open(f'/home/accoleon/wowmidnight-runtime/evidence/i1903pj/pk/{s}/{k}.pkl','rb')); m=P['mem']
cum=C.defaultdict(lambda:C.Counter()); first={}
for e in P['ev']:
    if e[0]>t1: break
    d=e[4]
    if (e[2],e[3])==('damage','done'):
        g=d['target_guid']; cum[g][m.get(e[1])]+=d['amount']; first.setdefault((g,m.get(e[1])),e[0])
    if e[0]<t0: continue
    n=m.get(e[1],'-'); x=f"({e[5]:.0f},{e[6]:.0f})" if e[5] is not None else ''
    if (e[2],e[3])==('damage','taken'):
        g=d['source_guid']
        if who and who not in d['source'] and n in('Blood',): continue
        if not g.startswith('Creature'): continue
        print(f"{e[0]:.2f} {n}{x} HIT by {d['source']}#{g[-4:]} spell {d['spell']} {d['kind']} {d['outcome']} {100*d['damage']/d['max_hp']:.0f}%+abs{100*d['absorbed']/d['max_hp']:.0f} ->{100*d['hp']/d['max_hp']:.0f}% | dmg done: {({a:v//1000 for a,v in cum[g].items()})} first {({a:round(first[g,a],1) for a in cum[g]})}")
    elif e[2]=='death': print(f"{e[0]:.2f} {n}{x} DEATH.{e[3]} {d.get('killer_name','')}")
    elif e[2]=='controller' and e[3] in('loose_stop','after_tank','after_tank_end','leader','stop_order'): print(f"{e[0]:.2f} {n}{x} {e[3]} {str(d)[:260]}")
    elif e[2]=='target' and e[3] in('assist','threat_hold','tank_pack'): print(f"{e[0]:.2f} {n}{x} {e[2]}.{e[3]} {d.get('what')} {d.get('target','')} {d.get('reason','')} {str(d)[:200] if e[3]!='assist' else ''}")
    elif e[2]=='rotation' and e[3] in('cast','cast_verified','peel_cast','peel','taunt') and (n in('Blood','Brewmaster') or d.get('spell') in(100,6544,36554,185313,1856,1966,5277)): print(f"{e[0]:.2f} {n}{x} {e[3]} {str(d)[:210]}")
    elif e[2] in('knockback','lead') or (e[2],e[3]) in(('avoid','hazard'),('pull','gather')) and n=='Blood': print(f"{e[0]:.2f} {n}{x} {e[2]}.{e[3]} {str(d)[:150]}")
