import json,collections as C,sys
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nz/tree/docs/evidence/i1903ja/readers'); import casts_lib as L
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nz/work/'
R=json.load(open(W+'retail.json'));O=json.load(open(W+'ours.json'));M=json.load(open(W+'more.json'))
dk={i for i,r in enumerate(R['runs']) if M[r['code']]['players'].get(str(r['tank']),[0,''])[1]=='DeathKnight' and r['level']>=10}
def f(D,ok):
    a=C.Counter();s=C.Counter();lo=C.defaultdict(C.Counter);lead=C.defaultdict(list)
    for x in D['units']:
        if not ok(x): continue
        for p,q in L.life(x):
            h=sorted(k[0] for k in x['hits'] if k[1] in(1,) and p<=k[0]<=q)
            if len(h)>2: a[x['entry']]+=len(h)-1; s[x['entry']]+=h[-1]-h[0]; lead[x['entry']].append((h[0]-p,q-h[-1]))
            for u,v in zip(h,h[1:]):
                d=v-u; lo[x['entry']]['ideal' if d<2.6 else '4.0' if 3.9<d<4.1 else '<8' if d<8 else '8+']+=d
    return a,s,lo,lead
A,B=f(R,lambda x:x['run'] in dk),f(O,lambda x:1)
m=lambda v:sorted(v)[len(v)//2]
for e in(241808,241809,241813,241816,241872,241874,241876,241911,245143,245146):
    print(L.NAME[e],'first to last swing: DK logs %.3f ours %.3f'%(A[0][e]/A[1][e],B[0][e]/B[1][e]),'time share',{k:(round(100*A[2][e][k]/A[1][e]),round(100*B[2][e][k]/B[1][e])) for k in('ideal','4.0','<8','8+')},'lead/tail s',[(round(m([l[i] for l in X[3][e]]),1)) for X in(A,B) for i in(0,1)])
