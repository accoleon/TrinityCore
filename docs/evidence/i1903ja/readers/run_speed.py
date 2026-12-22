import json,sys,math,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903ja/tree/docs/evidence/i1903ja/readers'); import casts_lib as L
W='/home/accoleon/wowmidnight-runtime/evidence/i1903ja/work/'
D=json.load(open(W+'retail.json')); H=C.defaultdict(C.Counter); mv=C.defaultdict(list)
for x in D['units']:
    if x['entry'] not in L.NAME: continue
    P=x['pos']
    for i in range(len(P)-2):
        a,b,c=P[i:i+3]
        if .4<b[0]-a[0]<1.6 and .4<c[0]-b[0]<1.6:
            u=math.dist(a[1:3],b[1:3])/(b[0]-a[0]); v=math.dist(c[1:3],b[1:3])/(c[0]-b[0]); w=math.dist(a[1:3],c[1:3])/(c[0]-a[0])
            if w>5 and abs(u-v)<.35: H[x['entry']][round(w*4)/4]+=1   # a straight, steady run
    for c in x['casts']:
        if c[2]=='begin' and c[4] is not None:
            f=next((e for e in x['casts'] if e[2]=='cast' and e[1]==c[1] and 0<e[0]-c[0]<7 and e[4] is not None),None)
            if f: mv[x['entry'],c[1]].append(math.dist(c[4:6],f[4:6]))
for e,h in H.items(): print(L.NAME[e],e,sum(h.values()),' '.join(f'{k}:{v}' for k,v in sorted(h.items()) if v>1))
for k,v in sorted(mv.items()): print(L.NAME[k[0]],L.SP.get(k[1],k[1]),'moved during a finished cast',L.show(v))
O=json.load(open(W+'ours.json')); hp=C.defaultdict(list); lvl=lambda k:1+round((1.07**(min(k,10)-1)*1.1**max(k-10,0)-1)*100)/100
for x in O['units']:
    if x['entry'] in L.NAME and x['killed'] and len(x['dealt'])==1: hp[x['entry']].append(x['dealt'][0][2]/lvl(x['level'])/1.2/1e6)
for e,v in sorted(hp.items()): print('ours: damage to kill at +1',L.NAME[e],L.show(v))
