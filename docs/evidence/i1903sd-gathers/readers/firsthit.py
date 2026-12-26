# which abilities are the first damage on a creature in the logs (no damage by or on the party with it before), and how often each hits at all
import pickle,collections as C
RUNS=['22980036','23320902','23351536','24460440','24953478','26019547','26582959','26968381','26976463','27177711','27217303','27263458']
F=C.Counter(); N=C.Counter(); names={}; W=(1301157,1306639,1310209,1286970,153640,1309309,1287663)
B=C.Counter()
for r in RUNS:
    o=pickle.load(open(f'../ref/{r}.pkl','rb')); ac=o['actors']; pl=o['players']; own=o['owner']; names.update(o['abilities'])
    ev=[]
    for t,e in o['DamageDone','Friendlies']:
        a=ac.get(e.get('targetID'),(0,'','Player')); 
        if a[2]=='Player' or e.get('targetID') in own or not a[0] or a[1] in('Snake','Timid Treehopper','Starvation Effigy'): continue
        ev.append((t,(e['targetID'],e.get('targetInstance',0)),e['abilityGameID'],1))
    for t,e in o['DamageTaken','Friendlies']+o['Casts','Enemies']:
        ev.append((t-.001,(e.get('sourceID'),e.get('sourceInstance',0)),0,0))
    for t,e in o['Debuffs','Enemies']: ev.append((t-.0005,(e.get('targetID'),e.get('targetInstance',0)),0,0))
    ev.sort(); seen=set(); seenT={}
    for t,k,a,d in ev:
        if d: N[a]+=1
        if k not in seen:
            seen.add(k)
            if d: F[a]+=1
for a,n in F.most_common(45): print(names.get(a),a,'first on',n,'of hits',N[a])
print('---'); 
for a in W: print(names.get(a),a,'first on',F[a],'of',N[a])
