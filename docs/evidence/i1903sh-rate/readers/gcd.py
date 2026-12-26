"""Press rate: distinct presses a minute at 4+ creatures, gaps between presses. gcd.py DB"""
from aur import *
SK={'Rogue-Subtlety':1.0,'Mage-Arcane':1.5,'Warlock-Demonology':1.5,'Warrior-Arms':1.5,'Shaman-Enhancement':1.5}
if __name__=='__main__':
  db=sys.argv[1]
  for route in ROUTES:
    for spec in SK:
      L=load_ref(route)
      if spec not in {d[1] for d in L.dmg}: continue
      print('\n##',route,spec)
      for lab,s in [('log',L)]+[(o.name,o) for o in load_ours(db,route)]:
        N=struck(s); C_=[]
        for c in s.casts:
            if c[1]!=spec or c[0]<0: continue
            if C_ and c[2]==C_[-1][1] and c[0]-C_[-1][0]<.45: continue
            C_.append((c[0],c[2]))
        for lo,hi,nm in ((2,4,'4+'),(0,1,'1-3')):
            sec=sum(1 for k in N.values() if lo<=k<=hi); K=C.Counter(SPELLS.name(x) for t,x in C_ if lo<=(N.get(int(t)) if N.get(int(t)) is not None else -1)<=hi)
            T_=[t for t,_ in C_]; g=[]
            for a,z in zip(T_,T_[1:]):
                k=N.get(int(a)); 
                if k is not None and lo<=k<=hi: g.append(z-a)
            print(f'{lab} {nm} {sec}s presses/min {sum(K.values())/max(sec,1)*60:.1f}; gaps>2s share {sum(x-1.2 for x in g if x>2)/max(sec,1):.2f};',', '.join(f'{n} {v/max(sec,1)*60:.1f}' for n,v in K.most_common(15)))
