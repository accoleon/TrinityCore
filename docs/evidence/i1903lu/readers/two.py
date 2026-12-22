import sys; from norm import *; from feasts import hoard
F,SP=1238725,245855
for tag,lv in (('ks',24),('ks',20),('ky',24),('ky',20),('jx',24)):
    tot=0;inn=0; ep=[]
    for r in ours(tag):
        if r['level']!=lv: continue
        S={}
        for b in r['B']+r['C']:
            if b[1]==SP: S.setdefault(b[2],[]).append(b[0])
        for k,v in r['don'].items():
            if k[0]==SP and k[1]: S.setdefault(k[1],[]).extend(x[0] for x in v)
        iv=[]
        for u,v in S.items():
            v.sort(); a=v[0];p=a
            for t in v[1:]+[1e9]:
                if t-p>15: iv.append((a,p,u)); a=t
                p=t
        for i in iv:
            for j in iv:
                if i[2]!=j[2] and i[0]<=j[0]<i[1]-2:
                    d=[x for x in r['D'] if x[2]==F and j[0]<x[0]<min(i[1],j[1])+8]
                    ev=[(round(t,1),y,{k:c.get(k) for k in('result','why','picker','entry','name','undrawn','chain','creatures') if k in c}) for t,y,c in r['raw']['chain'] if j[0]-25<t<j[0]+1 and (y=='pull' or c.get('entry')==SP or c.get('result') in('join','brought','walk','pulling'))]
                    ep.append((r['name'],[round(x) for x in i[:2]],[round(x) for x in j[:2]],'feast deaths',len(d),'later',len([x for x in r['D'] if 0<x[0]-j[0]<60]),ev[-5:]))
        tot+=sum(x[2]==F for x in r['D'])
    print(tag,lv,'feast deaths',tot,'pairs',len(ep))
    for e in ep[:14]: print('   ',str(e)[:900])
