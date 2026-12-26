"""Party damage a fight second (party over 0.2 M in it) to second 620, per key and pooled, with and without the keys with a death; damage by spec. party.py DB..."""
from sh import *; import statistics as S
def fight(s):
    D=C.Counter()
    for d in s.dmg:
        if 0<=d[0]<W: D[int(d[0])]+=d[3]
    a=[x for x in D if D[x]>2e5]; return len(a),sum(D[x] for x in a)
def deaths(d,s): return [(round((t-s.st)/1000),mc.SPEC_NAMES.get(s.mem[g][0]) if g in s.mem else '?') for t,g in d.execute("select t,guid from event_row where run_id=? and instance_id=? and feature='death' and type='died' and t between ? and ? order by t",(s.run,s.inst,s.st,s.st+W*1000))]
for db in sys.argv[1:]:
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); print('#',os.path.basename(db))
    for r in ROUTES:
        n,l=fight(load_ref(r)); print(f'{r}: log {l/1e6:.0f} M in {n} fight s = {l/n/1e6:.2f} M/s'); A=[]
        for s in load_ours(db,r):
            m,o=fight(s); x=deaths(d,s); A.append((o/m/(l/n),o/l,len(x))); print(f'   {s.name}: {o/1e6:.0f} M in {m} fight s = {o/m/1e6:.2f} M/s, ratio {A[-1][0]:.2f}, of the log\'s damage {A[-1][1]:.2f}, deaths {x}')
        c=[a[0] for a in A if not a[2]]
        if A: print(f'   all keys: median {S.median(a[0] for a in A):.2f} worst {min(a[0] for a in A):.2f}; without a death: {len(c)} keys, '+(f'median {S.median(c):.2f} worst {min(c):.2f}' if c else 'none'))
