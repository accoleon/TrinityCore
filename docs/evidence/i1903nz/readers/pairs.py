import json,collections as C,sqlite3,csv,math,sys
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903nz/tree/docs/evidence/i1903ja/readers'); import casts_lib as L
W='/home/accoleon/wowmidnight-runtime/evidence/i1903nz/work/'
R=json.load(open(W+'retail.json'))
sp=[]
for r in csv.DictReader(open(W+'spawns.tsv'),delimiter='\t'):
    if '8' in r['d'].split(','): sp.append(dict(guid=int(r['guid']),id=int(r['id']),x=float(r['x']),y=float(r['y']),m=int(r['m']),l=r['l'],p=r['p']))
S={s['guid']:s for s in sp}
E={s['id'] for s in sp}&set(L.NAME)
# retail: greedy map unit -> spawn by first position, one to one per run
pairs=C.Counter(); seen=C.Counter(); dist=[]
gap=C.defaultdict(list)
runs=0
for r in range(len(R['runs'])):
    U=[x for x in R['units'] if x['run']==r and x['entry'] in E and x['pos'] and x['taken'][0] is not None]
    if len(U)<30: continue
    runs+=1
    cand=sorted((math.dist((x['pos'][0][1],x['pos'][0][2]),(s['x'],s['y'])),i,s['guid']) for i,x in enumerate(U) for s in sp if s['id']==x['entry'])
    mu={};ms=set()
    for d,i,g in cand:
        if d>60: break
        if i in mu or g in ms: continue
        mu[i]=g; ms.add(g); dist.append(d)
    iv={}
    for i,g in mu.items():
        l=L.life(U[i]); iv[g]=(l[0][0],l[-1][1]); seen[g]+=1
    gs=sorted(iv)
    for a in gs:
        for b in gs:
            if a<b:
                gap[a,b].append(max(iv[a][0],iv[b][0])-min(iv[a][1],iv[b][1]))
                if iv[a][0]<iv[b][1] and iv[b][0]<iv[a][1]: pairs[a,b]+=1
print('retail runs',runs,'mapped median dist',sorted(dist)[len(dist)//2])
# ours
c=sqlite3.connect('file:%sno.sqlite?mode=ro'%W,uri=True)
eng=[];kill={}
for t,p in c.execute("select t,payload from event where run_id=3 and feature='pull' and type in('engaged') order by t"):
    d=json.loads(p); eng.append((t/1000,d['instance_id'],d['spawn_id'],d['entry'],d['victim'],d['in_pack'],d['x'],d['y']))
print('off pack by spawn')
off=[e for e in eng if not e[5] and e[2] in S]
cnt=C.defaultdict(list)
for t,i,g,en,v,_,x,y in off:
    # who engaged just before within 12 yd / same formation
    near=[(round(t-e[0],1),e[2],round(math.dist((x,y),(e[6],e[7])))) for e in eng if e[1]==i and e[2]!=g and 0<=t-e[0]<=2.5 and math.dist((x,y),(e[6],e[7]))<12]
    form=any(S.get(n[1],{}).get('l')==S[g]['l']!='NULL' for n in near)
    # fighting now
    cur={e[2] for e in eng if e[1]==i and 0<t-e[0]<40 and e[2] in S and e[2]!=g}
    never=sorted(h for h in cur if pairs[min(g,h),max(g,h)]==0 and seen[g]>5 and seen[h]>5)
    cnt[g].append((i,round(t)%100000,v,'form' if form else 'assist' if near else 'patrol' if S[g]['m']==2 or S[g]['p'] not in('NULL','0') else 'aggro',len(cur),len(never),near[:2]))
why=C.Counter()
for g,v in sorted(cnt.items(),key=lambda k:-len(k[1])):
    why.update(a[3] for a in v)
    print(g,L.NAME.get(S[g]['id']),'n',len(v),'seen',seen[g],dict(C.Counter(a[3] for a in v)),'never-with',[a[5] for a in v],'/',[a[4] for a in v],v[0][6])
print(why)
json.dump(dict(pairs={'%d,%d'%k:v for k,v in pairs.items()},seen=seen),open(W+'pairs.json','w'))
print('=== all: pairs fought together by us, both seen in logs >5 runs, never together there')
off={(e[1],e[2]) for e in eng if not e[5]}
kl={}
for t,p in c.execute("select t,payload from event where run_id=3 and feature='pull' and type='kill' order by t"):
    d=json.loads(p); kl.setdefault((d.get('instance_id'),d.get('spawn_id')),[]).append(t/1000)
print(len(kl), list(kl.items())[:2])
iv={}
for t,i,g,*_ in eng:
    if g in S and (i,g) not in iv:
        k=[a for a in kl.get((i,g),[]) if a>=t]; iv[i,g]=(t,k[0] if k else t+60)
nw=C.Counter()
for i in range(1,9):
    gs=sorted(g for (j,g) in iv if j==i)
    for a in gs:
        for b in gs:
            if a<b and iv[i,a][0]<iv[i,b][1] and iv[i,b][0]<iv[i,a][1] and seen[a]>5 and seen[b]>5 and pairs[a,b]==0: nw[a,b]+=1
print(len(nw)); 
for (a,b),n in nw.most_common(30): print(n,a,L.NAME.get(S[a]['id']),b,L.NAME.get(S[b]['id']),'closest in time in logs %.0f s'%min(gap[a,b]), 'yd %.0f'%math.dist((S[a]['x'],S[a]['y']),(S[b]['x'],S[b]['y'])))
print({g:(S[g]['id'],S[g]['x'],S[g]['y'],S[g]['m'],S[g]['p']) for g in(11000640,12190000,12190001,11000593,11000498,11000565,11000545,11000646) if g in S})
for x in R['units']:
    if x['entry']==245855 and x['pos'] and x['level']>=18: print(x['level'],x['run'],x['pos'][0],x['taken'],end=' | ')
print({g:v for g,v in seen.items() if S[g]['id']==245855},[ (s['guid'],s['x'],s['y'],s['m'],s['p']) for s in sp if s['id']==245855])
