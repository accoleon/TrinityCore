import collections
src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
SP_=mpc.Spells() if hasattr(mpc,'Spells') else None
x=ref('27677950'); t=x.by_role('tank')[0]
class A:
    def get(self,k,d="?"):
        return SP_.name(k) or d
ab=A()
f=lambda e:x.fs(e['timestamp'])
H=[e for e in x.events('Healing','Friendlies',0,140,check=False) if e.get('targetID')==t]
q=collections.defaultdict(lambda:[0,0,0,0,set()])
for e in H:
    k=(e['abilityGameID'],ab.get(e['abilityGameID'],'?'),e['type']); q[k][0]+=1; q[k][1]+=e.get('amount',0); q[k][2]+=e.get('overheal',0); q[k][4].add(e.get('sourceID'))
for k,v in sorted(q.items(),key=lambda z:-z[1][1])[:35]: print(k,v)
print('--- solace')
for e in [e for e in H if ab.get(e['abilityGameID'])=='Solace'][:40]: print(round(f(e),1),e)
