import json,collections as C,statistics as st
R=json.load(open('retail.json')); O=json.load(open('ours.json')); M=json.load(open('more.json'))
q=lambda v,p:sorted(v)[int(round(p*(len(v)-1)))] if v else None
# bolt target against who has already acted on that creature
for s,e in((1241214,241814),(1246687,245139)):
    b=C.Counter(); 
    for x in R['units']:
        if x['entry']!=e or not (x['casts'] or x['hits']): continue
        T=R['runs'][x['run']]['tank']; t0=min([c[0] for c in x['casts']]+[h[0] for h in x['hits']])
        k=0
        for c in x['casts']:
            if c[1]==s and c[2]=='cast':
                d=c[0]-t0; bk='<3' if d<3 else '<6' if d<6 else '<10' if d<10 else '<20' if d<20 else '>20'
                b[bk,c[3]==T]+=1
    print(s,{k:(b[k,True],b[k,False]) for k in('<3','<6','<10','<20','>20')})
# summon to pulse
d=[];d2=[]
for r in range(len(R['runs'])):
    A=sorted(c[0] for x in R['units'] if x['run']==r and x['entry']==245143 for c in x['casts'] if c[1]==1246820)
    B=sorted(c[0] for x in R['units'] if x['run']==r and x['entry']==248666 for c in x['casts'] if c[1]==1246821)
    for b in B:
        p=[a for a in A if a<=b+.01]
        if p: d.append(b-p[-1])
print('summon to Searing Magma', [round(q(d,p),3) for p in(.05,.25,.5,.75,.95)],len(d))
# totem hits: per totem, targets per 0.25 s pulse
