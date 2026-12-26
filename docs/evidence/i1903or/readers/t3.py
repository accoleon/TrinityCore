import pickle,collections as C,bisect
def low_others(H,tk,t,ms):
    r=[]
    for g,L in H.items():
        if g==tk: continue
        k=bisect.bisect_right(L,t-(1 if ms else .001),key=lambda x:x[0])-1
        if k>=0 and L[k][1]>0: r.append(L[k][1])
    return min(r) if r else 100
D=pickle.load(open('logs.pkl','rb')); S={}
for i,d in D.items(): S[i]=[dict(x,oth=low_others(d['H'],d['tk'],x['t'],0)) for x in d['rows'] if not x['boss'] and x['n']>=4 and x['s'] in('FoL','HL','WoG','HS','LoH')]
S['logs']=[x for v in list(S.values()) for x in v]
for n in('om','oq'): S[n]=[dict(x,oth=low_others(k['H'],k['tk'],x['ms'],1)) for k in pickle.load(open(n+'.pkl','rb')) if k['route']=='log-24460440' for x in k['rows'] if not x['dead'] and x['n']>=4 and 24<x['t']<130 and x['s'] in('FoL','HL','WoG','HS','LoH')]
print('share of heals on the tank, by tank health (rows) and the lowest other (cols <50,50-65,65-80,80-101)')
for n in('24460440','logs','om','oq'):
    print(n)
    for a,b in((0,35),(35,50),(50,65),(65,80),(80,90),(90,101)):
        c=[]
        for lo,hi in((0,50),(50,65),(65,80),(80,101)):
            q=[x for x in S[n] if a<=x['tank']<b and lo<=x['oth']<hi and x['tg']!='enemy']; c.append(f"{round(100*sum(x['tg']=='tank' for x in q)/len(q)) if q else -1:4d}/{len(q):3d}")
        print('  tank',a,b,c)
    q=[x for x in S[n] if x['tg']!='enemy']; print('   target health at the cast: median',sorted(x['thp'] or 100 for x in q)[len(q)//2],'share >=90',{s:round(sum((x['thp'] or 100)>=90 for x in q if x['s']==s)/max(1,sum(x['s']==s for x in q)),2) for s in('FoL','HL','WoG')},'beaconed target',{s:round(sum(x['bol'] or x['bof'] for x in q if x['s']==s)/max(1,sum(x['s']==s for x in q)),2) for s in('FoL','HL','WoG')},'bos',{s:round(sum(x['bos'] for x in q if x['s']==s)/max(1,sum(x['s']==s for x in q)),2) for s in('FoL','HL','WoG')})
    if n=='logs':
        for i in D: q=[x for x in S[i] if x['tg']!='enemy']; print('   ',i,'tank share',round(sum(x['tg']=='tank' for x in q)/len(q),2),'thp med',round(sorted(x['thp'] or 100 for x in q)[len(q)//2]),'bol/bof',round(sum(x['bol'] or x['bof'] for x in q if x['s']=='FoL')/sum(x['s']=='FoL' for x in q),2),'BoL/BoF bearer time',end=' ')
        for i,d in D.items():
            for a in(53563,156910): 
                c=C.Counter()
                for g in d['pl']:
                    L=d['A'].get((g,a),[]); on=None
                    for t,ty,k in L:
                        if 'remove' in ty:
                            if on is not None or t: c[d['pl'][g]['spec']]+=t-(on or 0)
                            on=None
                        elif on is None: on=t
                    if on is not None: c[d['pl'][g]['spec']]+=1500-on
                print('\n   ',i,a,{k:round(v) for k,v in c.items()},end='')
        print()
