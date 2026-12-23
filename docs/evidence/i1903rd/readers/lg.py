import sys; sys.path.insert(0,'a/rd'); import lib,collections as C
S=lib.load('logs.pkl')
N={241809:'Yearling',241808:'Matriarch',241813:'Thornclaw',241814:'Tender',245855:'Spirit',245567:'Effigy',241816:'Striker',241812:'BOSS'}
for k,s in S.items():
    print(k)
    for g,v in sorted(s.spans.items(),key=lambda x:x[1][0][0]):
        if v[0][0]<440: print('  ',N.get(s.ent[g],s.ent[g]),g,' '.join(f"{a:.0f}-{b:.0f}" for a,b in v),'killed' if g in s.kill else '-')
