# references: Harsh Winds 1252825 damage windows, and the windows' start relative to each Avatar tag
import json,glob
for f in sorted(glob.glob('/home/accoleon/wowmidnight-runtime/evidence/i1903hg/work/ref/ref_*.json')):
    d=json.load(open(f)); act={a['id']:a for a in d['actors']}; sub={a['id']:a['subType'] for a in d['actors'] if a['type']=='Player'}
    ev=sorted(d['events'],key=lambda e:e['timestamp']); t0=d['t0']; ids={a['gameID'] for a in d['abilities'] if 'Harsh Wind' in (a['name'] or '')}
    W=[]
    for e in ev:
        if e['abilityGameID'] in ids and e.get('targetID') in sub:
            t=(e['timestamp']-t0)/1000
            if not W or t-W[-1][1]>6: W.append([t,t,0,set()])
            W[-1][1]=t; W[-1][2]+=1; W[-1][3].add(sub[e['targetID']])
    av={}
    for e in ev:
        for a,i in((e.get('sourceID'),e.get('sourceInstance',1)),(e.get('targetID'),e.get('targetInstance',1))):
            if act.get(a,{}).get('gameID')==241869 and (a,i) not in av: av[a,i]=(e['timestamp']-t0)/1000
    print('+%d'%d['level'],'tags',[round(v) for v in av.values()],'winds',[(round(a),round(b),n,len(s)) for a,b,n,s in W],ids)
