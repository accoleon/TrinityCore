import json; from lib import *
G={49576:'Death Grip',108199:"Gorefiend's Grasp",383269:'Abomination Limb',47528:'Mind Freeze',221562:'Asphyxiate',207167:'Blinding Sleet',43265:'DnD',152280:'Defile',315443:'AbomLimb',56222:'Dark Command',50842:'Blood Boil'}
for nm,f,n0 in(('+21','/tmp/qy/ref21.json',246404),('+24','/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/ref.json',246404)):
    R=json.load(open(f)); a=min(x[0] for x in R['done'] if x[2]==n0)
    print(nm,[(round(x[0]-a,1),G[x[2]]) for x in R['casts'] if x[1]=='Blood' and x[2] in G and x[2] not in(50842,) and -40<=x[0]-a<=70])
    print('   all grips of the key',C.Counter(G[x[2]] for x in R['casts'] if x[1]=='Blood' and x[2] in G))
    print('   tank',[(round(q[0]-a),round(q[1]),round(q[2])) for q in R['tank'] if -40<=q[0]-a<=60][::max(1,len([q for q in R['tank'] if -40<=q[0]-a<=60])//20)])
for s,k in (('qr','aa'),('qr','ac'),('qr','ad'),('qr','ba'),('qf','aa'),('qf','ab')):
    P=load(s,k); a=[x for x in P['enc'] if x[0]=='Nalorakk'][0][1]; tank=next(g for g,m in P['mem'].items() if m=='Blood')
    print(s,k,[(round(e[0]-a,1),G[e[4]['spell']],e[4].get('target_entry')) for e in P['ev'] if e[1]==tank and e[2]=='rotation' and e[3]=='cast' and e[4].get('spell') in G and e[4]['spell']!=50842 and -40<=e[0]-a<=100])
