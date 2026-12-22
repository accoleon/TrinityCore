import pickle,math,collections as C
d=pickle.load(open('/tmp/hn/ref.pkl','rb'));R=d['R'];A=d['A'];AB=d['AB']
nm=lambda e:AB.get(e.get('abilityGameID'),e.get('abilityGameID'))
pos=C.defaultdict(dict)  # player -> t -> (x,y,facing,hp)
for k,v in R.items():
    for e in v:
        if 'x' not in e or e['t']>62: continue
        a=e['sourceID'] if e.get('resourceActor')==1 else e.get('targetID')
        inst=e.get('sourceInstance' if e.get('resourceActor')==1 else 'targetInstance') or 0
        pos[(a,inst)][e['t']]=(e['y']/100,-e['x']/100,e.get('facing',0)/100,100*e.get('hitPoints',0)/max(1,e.get('maxHitPoints',1)),e.get('absorb'))
pickle.dump(dict(pos),open('/tmp/hn/refpos.pkl','wb'))
N=lambda i,n=0:(A.get(i,{}).get('name','?')[:12] if A.get(i,{}).get('type')!='Player' else {1:'BREW',2:'FERAL',3:'RESTO',4:'ARMS',5:'OUTLAW'}.get(i,'P'))+(f'#{n}' if n else '')
T=1
last=None
ev=[]
for t,p in sorted(pos[(1,0)].items()):
    if last and t-last[0]<0.9: continue
    sp=math.dist(p[:2],last[1][:2])/(t-last[0]) if last else 0
    ev.append((t,f"POS {p[0]:.1f},{p[1]:.1f} f{p[2]:.2f} v{sp:.1f} hp{p[3]:.0f}")); last=(t,p)
for e in R['Casts/Friendlies']:
    if e['type']=='cast' and e['sourceID']==1: ev.append((e['t'],f"CAST {nm(e)} -> {N(e.get('targetID'),e.get('targetInstance'))}"))
for e in R['Buffs/Friendlies']:
    if e.get('targetID')==1 and 'apply' in e['type'] or e.get('targetID')==1 and e['type']=='removebuff':
        ev.append((e['t'],f"{'+' if 'apply' in e['type'] else '-'}buff {nm(e)} by {N(e.get('sourceID'))} {e.get('stack','')}"))
for e in R['Debuffs/Friendlies']:
    if e.get('targetID')==1: ev.append((e['t'],f"{e['type']} {nm(e)} by {N(e.get('sourceID'),e.get('sourceInstance'))}"))
for e in R['DamageDone/Enemies']:
    if e.get('targetID')==1: ev.append((e['t'],f"HIT {nm(e)} hit{e.get('hitType')} amt{e.get('amount',0)//1000}k abs{e.get('absorbed',0)//1000}k from {N(e.get('sourceID'),e.get('sourceInstance'))}@{e.get('y',0)/100:.0f},{-e.get('x',0)/100:.0f}"))
seen=set()
for e in R['DamageDone/Friendlies']:
    k=(e.get('targetID'),e.get('targetInstance'))
    if k not in seen and A.get(e.get('targetID'),{}).get('type')=='NPC': seen.add(k); ev.append((e['t'],f"FIRSTHIT by {N(e['sourceID'])} {nm(e)} on {N(*k)}"))
for t,s in sorted(ev):
    if t<=48: print(f"{t:6.2f} {s}")
