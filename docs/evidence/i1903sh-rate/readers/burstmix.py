"""The missing damage split by the member's own major cooldown: seconds by creatures struck and by the 25 s after the cooldown (in) or not (out). burstmix.py DB [KEYS]"""
from sh import *
ANC={'Rogue-Subtlety':121471,'Mage-Arcane':365350,'Warlock-Demonology':265187,'Warrior-Arms':107574,'Shaman-Enhancement':114051}
G=[(1,3),(4,6),(7,10),(11,99)]
def g(n): return next(i for i,(a,c) in enumerate(G) if a<=n<=c)
def side(S,spec):
    sec=C.Counter(); D=C.Counter()
    for s in S:
        tg=C.defaultdict(set)
        for d in s.dmg: tg[int(d[0])].add(d[4])
        N=struck(s); A=[c[0] for c in s.casts if c[1]==spec and c[2]==ANC[spec]]
        st={x:(g(len(tg[x]|tg.get(x-1,set())|tg.get(x+1,set()))), any(a-1<=x<a+24 for a in A)) for x in N}
        for v in st.values(): sec[v]+=1
        for d in s.dmg:
            if d[1]==spec and d[0]>=0 and int(d[0]) in st: D[st[int(d[0])]]+=d[3]
    return sec,D
if __name__=='__main__':
  keys=sys.argv[2].split(',') if len(sys.argv)>2 else None
  for route in ROUTES:
    for spec in ANC:
      L=load_ref(route)
      if spec not in {d[1] for d in L.dmg}: continue
      O=[s for s in load_ours(sys.argv[1],route) if not keys or s.name in keys]; n=len(O)
      if not n: continue
      a,b_=side([L],spec),side(O,spec); R=lambda p,k:p[1][k]/p[0][k]/1e3 if p[0][k] else 0
      print(f'\n{route} {spec}: '+' | '.join(f'{G[k[0]][0]}+ {"in " if k[1] else "out"} sec {a[0][k]}/{b_[0][k]/n:.0f} k/s {R(a,k):.0f}/{R(b_,k):.0f}' for k in sorted(set(a[0])|set(b_[0]))))
      rate=sum((R(a,k)-R(b_,k))*b_[0][k]/n for k in b_[0] if a[0][k] and b_[0][k])/1e3; mix=(sum(a[1].values())-sum(b_[1].values())/n)/1e6-rate
      per={('in' if k[1] else 'out',G[k[0]][0]):round((R(a,k)-R(b_,k))*b_[0][k]/n/1e3,1) for k in sorted(b_[0]) if a[0][k]}
      print(f'   log {sum(a[1].values())/1e6:.0f} M ours {sum(b_[1].values())/n/1e6:.0f} M; by the seconds {mix:.0f} M, by the rate in the same state {rate:.0f} M: {per}')
