"""combined.py W : the rounds summed by bot (r1+r2, and r0+r1+r2), with pairs.py's two sign-flip tests; and per group and round."""
import sys,random,re
W=sys.argv[1]
src=open(W+'/docs/evidence/i1916d-db-waits/readers/pairs.py').read()
ns={}; exec(src[:src.index('A,B=read(sys.argv[1])')],ns)
data={r:(ns['read'](f'{W}/{r}/base'),ns['read'](f'{W}/{r}/cand')) for r in ('r0','r1','r2')}
K=('quests turned in','experience from quests','levels gained','deaths')
for title,rs in (('new rounds r1+r2',('r1','r2')),('all rounds r0+r1+r2',('r0','r1','r2'))):
    names=data['r0'][0].keys()
    A,B=[{n:[sum(data[r][s][n][i] for r in rs) for i in range(4)] for n in names} for s in (0,1)]
    G={}
    for n in names: G.setdefault(n[:-1],[]).append(n)
    random.seed(1); print(f'\n### {title}\n| measure | base | candidate | chance by bot | chance by group | groups ahead base / candidate |\n|---|--:|--:|--:|--:|--:|')
    for i,k in enumerate(K):
        d=[B[n][i]-A[n][i] for n in names]; o=abs(sum(d))
        p=sum(abs(sum(x if random.random()<.5 else -x for x in d))>=o for _ in range(20000))/20000
        g=[sum(B[n][i]-A[n][i] for n in v) for v in G.values()]; m=len(g); og=abs(sum(g))
        q=sum(abs(sum(x if b>>j&1 else -x for j,x in enumerate(g)))>=og for b in range(1<<m))/(1<<m)
        print(f'| {k} | {sum(v[i] for v in A.values()):.0f} | {sum(v[i] for v in B.values()):.0f} | {p:.2f} | {q:.2f} | {sum(x<0 for x in g)} / {sum(x>0 for x in g)} |')
print('\n### by group and round: quests, experience, deaths, base -> candidate\n| group (first bot) | r0 | r1 | r2 |\n|---|---|---|---|')
G={}
for n in data['r0'][0]: G.setdefault(n[:-1],[]).append(n)
for g,v in sorted(G.items()):
    cells=[]
    for r in ('r0','r1','r2'):
        a,b=[[int(sum(data[r][s][n][i] for n in v)) for i in (0,1,3)] for s in (0,1)]
        cells.append(f'{a[0]}/{a[1]}/{a[2]} -> {b[0]}/{b[1]}/{b[2]}')
    print(f'| {v[0]} | '+' | '.join(cells)+' |')
print('\n### Highgora bots by round: quests, experience, levels, deaths')
for n in sorted(data['r0'][0]):
    if n.startswith('Highgora'): print(n,*[f"{r}: {[int(x) for x in data[r][0][n]]} -> {[int(x) for x in data[r][1][n]]}" for r in ('r0','r1','r2')],sep=' | ')
