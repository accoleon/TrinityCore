import pickle,collections
X=pickle.load(open('norm.pkl','rb')); O=pickle.load(open('ref24.pkl','rb'))
from plan import role
from q1b import gains
from norm import bell,TH
print(collections.Counter((e['type'],e['abilityGameID']) for o in O for e in o['ev']['Casts/E']).most_common(40))
print(collections.Counter(e['abilityGameID'] for o in O for e in o['ev']['DamageTaken/F']).most_common(25))
IM={642,31224,1022,45438,186265,204018}
for q,o in zip(X,O):
    B=bell(q); a=o['a']; nm=o['spec']; g=gains(q)
    im=[]
    st={}
    for e in o['ev']['Buffs/F']:
        if e['abilityGameID'] in IM and e.get('targetID') in nm:
            if e['type']=='applybuff': st[e['targetID'],e['abilityGameID']]=(e['timestamp']-a)/1000
            elif e['type']=='removebuff' and (e['targetID'],e['abilityGameID']) in st: im.append((nm[e['targetID']][:4],e['abilityGameID'],round(st.pop((e['targetID'],e['abilityGameID'])),1),round((e['timestamp']-a)/1000,1)))
    imm=[(round((e['timestamp']-a)/1000,1),nm.get(e.get('targetID')),e['abilityGameID'],e.get('hitType')) for e in o['ev']['DamageTaken/F'] if e['abilityGameID'] in(1234846,1234734,1235125,1234681) and e.get('hitType')==10]
    s=[]
    for i,b in enumerate(B[1:]):
        A=B[i]; s.append((round(b),sum(1 for x in g if A<x[0]<=b),sum(1 for e in o['ev']['Casts/E'] if e['abilityGameID']==1234740 and A<(e['timestamp']-a)/1000<b),sum(1 for e in o['ev']['Casts/E'] if e['abilityGameID']==1245593 and A<(e['timestamp']-a)/1000<b)))
    ov=[round((e['timestamp']-a)/1000) for e in o['ev']['Casts/E'] if e['abilityGameID'] in(1234021,)]
    print(q['id'],'gains/spawn casts/bursts',s,'\n   immunities',im,'\n   immune hits',imm)
