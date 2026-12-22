"""hits.py RUN PARTY GATHER A B: per second, percent of maximum health each member lost, by source and spell; positions; deaths; the tank's chain rows."""
from common import *; from stands import gathers
run,s,i,a,b=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),int(sys.argv[5]); P=[v for k,v in load(run).items() if k[1]==s][0]; ro=roles(P); G={v:g for g,v in ro.items()}; q=gathers(P)[i]; S=q['S']; B=C.defaultdict(lambda:C.defaultdict(float)); X=C.defaultdict(list)
for t,g,k,p,x,y in P['ev']:
    if not S+a*1000<=t<=S+b*1000: continue
    c=(t-S)//1000
    if k=='damage.taken': d=json.loads(p); B[c][ro[g],d.get('source_entry'),d.get('spell') or d.get('spell_id')]+=100*d['health_removed']/d['max_hp']
    elif k=='death.died': X[c].append('DIED '+ro[g])
    elif k=='pull.chain':
        d=json.loads(p)
        if d['result'] not in('party_approach','ring_failed','draw_failed'): X[c].append(ro[g]+':'+d['result']+(' '+str(d.get('entry','')) if d.get('entry') else '')+(' '+str(d.get('why')) if d.get('why') else ''))
    elif k=='way.round': d=json.loads(p); X[c].append(ro[g]+':way '+d['result'])
    elif k=='pull.secure': d=json.loads(p); X[c].append('secure '+d['result']+' unheld %s'%d['unheld'])
    elif k=='controller.order' and '"group_cooldown"' in p and '"fired"' in p: X[c].append(json.loads(p)['spell_name'])
for c in range(a,b):
    t=S+c*1000; T=at(P,G['tank'],t); 
    print('%+d'%c,' '.join(f"{m}:{d2(at(P,G[m],t),T):.0f}" for m in('heal','feral','arms','rogue')),'tank(%s)'%(','.join('%.0f'%v for v in T[:2]) if T else ''),{k[0]+'/'+str(k[1])+'/'+str(k[2] or 'melee'):round(v) for k,v in sorted(B[c].items(),key=lambda z:-z[1]) if v>=6},X[c])
