"""Damage taken from the abilities an escape leaves, a key; and where the members stood as the announced areas struck."""
from lib import *
D=load()
A=collections.defaultdict(lambda:collections.defaultdict(lambda:[0,0.]))
for t,g,ty,d,x,y in D['taken']:
    if not 95<=g<=134: continue
    v=A[d['spell']][KEY[party(g)][2:]]; v[0]+=1; v[1]+=d['health_removed']+d['absorbed']
AV={1297701:'Rotten Ground tick',1247030:'Poison Spear Volley',1240280:'Pulverize',1235635:'Raging Squall impact',1235641:'Raging Squall',1309947:'Harsh Winter',1235192:'Bonespike Slam',1235405:'Bonespiked',1242887:'Echoing Maul',1297797:'Forceful Slam',1247366:'Earthquake',1247367:'Earthquake dot',1263590:'Rimeshatter soak',1235795:'Shattering Frostspike',1297749:'Frozen Tempest outside',1255577:'Spectral Slash',1243408:'Echoing Fury'}
print('spell: hits, M a key (health and absorb) at +20 | +24')
tot={'20':0,'24':0}
for s,n in AV.items():
    v=A[s]; print('  %-24s %7d'%(n,s),*['%6.1f %7.2f |'%(v[l][0]/4,v[l][1]/4e6) for l in ('20','24')])
    for l in tot: tot[l]+=v[l][1]/4e6
print('sum',tot,'all damage taken',{l:sum(v[l][1] for v in A.values())/4e6 for l in ('20','24')})
print('strikes landed: spell, role, n, inside its edge, of these escaping, rooted')
c=collections.defaultdict(lambda:[0,0,0,0])
for t,g,ty,d,x,y in D['hazard']:
    if d['what']=='strike_landed':
        v=c[d['spell_id'],role(g)]; v[0]+=1; ins=d['edge_yd']<0; v[1]+=ins; v[2]+=ins and d['escaping']; v[3]+=ins and d['held']
for k,v in sorted(c.items()): print(k,v)
