import json,collections as C,sys
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nz/tree/docs/evidence/i1903ja/readers'); import casts_lib as L
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nz/work/'
O=json.load(open(W+'ours.json'));R=json.load(open(W+'retail.json'))
def tot(D,ours,lev):
    a=C.Counter();sec=C.Counter();un=C.defaultdict(set)
    for x in D['units']:
        if x['level']!=lev or x['entry'] is None: continue
        for lo,hi in L.life(x): sec[x['entry']]+=hi-lo
        un[x['entry']].add((x['run'],x['key']))
        for h in x['hits']:
            a[x['entry'],h[1]]+=(h[5]+h[6])
    return a,sec,{k:len(v) for k,v in un.items()}
nm={x['entry']:x.get('name') for x in R['units']}
for lev in(24,20):
    A=tot(R,0,lev);B=tot(O,1,lev); nr=sum(r['level']==lev for r in R['runs']); no=sum(r['level']==lev for r in O['runs'])
    print('level',lev,'runs',nr,no)
    print('creature spell | landed+absorbed per run retail, ours (M) | per second alive retail, ours (k) | ratio | seconds alive per run')
    keys=sorted(set(A[0])|set(B[0]),key=lambda k:-max(A[0][k]/nr,B[0][k]/no))
    for k in keys[:48]:
        ra=A[0][k]/A[1][k[0]]/1e3 if A[1][k[0]] else 0; rb=B[0][k]/B[1][k[0]]/1e3 if B[1][k[0]] else 0
        print(nm.get(k[0]),k,'| %.0f %.0f | %.1f %.1f | %.2f | %.0f %.0f'%(A[0][k]/nr/1e6,B[0][k]/no/1e6,ra,rb,rb/ra if ra else 0,A[1][k[0]]/nr,B[1][k[0]]/no))
c=C.Counter()
for x in R['units']:
    if x['entry']==251189:
        for k in x['casts']: c['cast',k[1],k[2]]+=1
        for h in x['hits']: c['hit',h[1]]+=1
print(c)
