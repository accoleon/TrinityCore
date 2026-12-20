# Blade Flurry 13877 copy before and after the i1903ak change, from the i1903ai Server.log debug lines (argv[1]).
# Old copy = before_armor x 36% x (1 + Versatility) x label (Deft Maneuvers x2 included); new = before_armor x 36% x label / 2.
import re,sys,statistics as st,collections
rx=re.compile(r'Blade Flurry 13877: \S+ copies (\d+) \((\d+) dealt, (\d+) before armor\) x(\d+)% grand melee (\S+) versatility (\S+) label x(\S+) -> (\d+)')
g=collections.defaultdict(lambda:([],[]))
for l in open(sys.argv[1],errors='replace'):
    m=rx.search(l)
    if not m: continue
    pre=float(m[3]); pct=float(m[4]); gm=float(m[5]); lab=float(m[7]); copy=float(m[8])
    if pre<=0: continue
    new=pre*pct/100*(1+gm/100)*lab/2
    g[lab][0].append(copy/pre); g[lab][1].append(new/pre)
ref={2.0:'0.360 (no Flawless Form, no Adrenaline Rush)',2.5:'0.477 (Flawless Form)',3.0:'0.522 (Flawless Form + Adrenaline Rush)',2.4:'- (Adrenaline Rush only: no reference group)'}
allo=[];alln=[]
for lab in sorted(g):
    o,n=g[lab]; allo+=o; alln+=n
    print(f'label x{lab:.2f} n {len(o):4d}  old median {st.median(o):.3f}  new median {st.median(n):.3f}  reference {ref.get(lab,"-")}')
print(f'all n {len(allo)}  old median {st.median(allo):.3f}  new median {st.median(alln):.3f}  reference all 0.522')
