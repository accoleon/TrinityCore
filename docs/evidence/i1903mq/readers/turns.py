import sys,collections as C,statistics as S
sys.path.insert(0,__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'../../i1903mp/readers')); from orders import load
SHORT={'Spirit of Hunger':'Spirit','Starvation Effigy':'Effigy','Earthwhisper Tender':'Tender'}
a=sys.argv[1]; n,O=load(a)
by=C.defaultdict(list)
for o in O: by[o['run'],o['party'],o['bot']].append(o)
c=C.defaultdict(list); clos=C.Counter()
for k,v in by.items():
    v.sort(key=lambda o:o['t0'])
    for i,o in enumerate(v):
        o['i']=i;o['seq']=v
        if o['end'] is None: continue
        nx=v[i+1] if i+1<len(v) else None
        near=nx and nx['t0']-o['end']<=100
        f=SHORT.get(o['name'],'other')+' '+o['role']
        if near:
            t=('same' if nx['guid']==o['guid'] else SHORT.get(nx['name'],'other'))+' '+nx['role']
        else: t='none'
        if 'Spirit' in f or 'Effigy' in f or 'Tender' in f or 'Spirit' in t or 'Effigy' in t or 'Tender' in t:
            back= near and any(x['guid']==o['guid'] and x['t0']-o['end']<8000 for x in v[i+2:i+6])
            c[f,t,o['reason']].append(((o['end']-o['t0'])/1000,o['dmg']>0,back))
print(n,'orders',len(O))
for k,v in sorted(c.items(),key=lambda x:-len(x[1]))[:45]:
    d=[x[0] for x in v]
    print(f"{len(v):5} {k[0]:15} -> {k[1]:15} {k[2]:14} held med {S.median(d):5.1f} nohit {sum(not x[1] for x in v):4} back<8s {sum(bool(x[2]) for x in v):4} <3s {sum(x<3 for x in d):4}")
