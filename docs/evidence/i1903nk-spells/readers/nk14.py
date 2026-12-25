from split import *
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
r=M.resolve_ref("24460440",cache); r=r[0] if isinstance(r,tuple) else r
R=refside("24460440",hi=1255); N=R['names']; pl=r.players()
m=next(x for x,s in R['members'].items() if s=='Warlock-Demonology'); a=stack0(R['hits']); print('stack',a)
sp=[(r.fs(e['timestamp']),e['spellPower']) for e in r.events("Casts","Friendlies",-8,1255) if e.get('sourceID')==m and e.get('spellPower')]
def S(t): 
    z=[p for u,p in sp if u<=t]; return z[-1] if z else sp[0][1]
for name,c in(("Implosion",1.3638*1.2*.96*1.0396*1.01),("Hand of Gul'dan",1),("Blaze",3.742),("Fel Firebolt",.19218*1.1),("Gloom Slash",.3178*2.619)):
    b=defaultdict(list)
    for h in R['hits']:
        if h[1]==m and nm(h[2],N)==name and not h[6] and h[0]<a+150: b[int((h[0]-a)//10)*10].append(h[3]/S(h[0])/c)
    print(name,{k:round(sorted(v)[len(v)//2],2) for k,v in sorted(b.items())})
E=[e for e in r.events("Buffs","Friendlies",-8,1255) if e.get('targetID')==m]
o=[]
for e in E:
    t=r.fs(e['timestamp'])
    if e['type'] in('applybuff','removebuff') and t<a+70: o.append((round(t-a,1),'+' if e['type']=='applybuff' else '-',nm(e['abilityGameID'],N) if e['abilityGameID'] in N else e['abilityGameID'],e['abilityGameID']))
print(o)
print('sp',[(round(t-a),p) for t,p in sp if t<a+80][::4])
