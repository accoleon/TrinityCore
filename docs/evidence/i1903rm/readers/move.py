# stand moves while creatures fight: party damage and deaths after, by how far the stand is from the last one
import pickle,math,statistics as S,collections as C
out=[]
for s in('qr','qz','rg'):
    for k in('aa','ab','ac','ad','ba','bb','bc','bd'):
        P=pickle.load(open(f'{s}/{k}.pkl','rb')); EV=P['ev']; mem=P['mem']; lv=20 if k[0]=='a' else 24
        dm=[(e[0],e[4]['amount']) for e in EV if e[2]=='damage' and e[3]=='done']; T=[t for t,_ in dm]
        import bisect
        pre=[0]
        for _,a in dm: pre.append(pre[-1]+a)
        rate=lambda a,b:(pre[bisect.bisect(T,b)]-pre[bisect.bisect(T,a)])/(b-a)
        died=[e[0] for e in EV if e[2]=='death' and e[3]=='died']
        stands=[(e[0],e[4].get('x'),e[4].get('y')) for e in EV if e[2]=='pull' and e[3]=='chain' and e[4].get('result')=='stand' and e[4].get('x')]
        O=pickle.load(open('slim.pkl','rb'))[s,k] if k=='aa' or True else None
        G=O['G']
        for (t0,x0,y0),(t1,x1,y1) in zip(stands,stands[1:]):
            old=sum(1 for a,b in G.values() if a<t1-12 and b>t1)
            tot=sum(1 for a,b in G.values() if a<t1 and b>t1)
            if old<3: continue
            nd=[d for d in died if t1-15<d<t1+30]
            out.append((s+k,lv,t1,math.dist((x0,y0),(x1,y1)),old,tot,rate(t1-25,t1-12),rate(t1-12,t1),rate(t1,t1+15),len(nd)))
for lv in(20,24):
    for lo,hi in((0,15),(15,35),(35,60),(60,400)):
        q=[o for o in out if o[1]==lv and lo<=o[3]<hi]
        if q: print(lv,f'stand moved {lo}-{hi} yd',len(q),'old alive %.0f'%S.median(o[4] for o in q),'damage before %.1fM on the way %.1fM (ratio %.2f) after %.1fM'%(S.median(o[6] for o in q)/1e6,S.median(o[7] for o in q)/1e6,S.median(o[7]/max(1,o[6]) for o in q),S.median(o[8] for o in q)/1e6),'with a death within 30 s',sum(o[9]>0 for o in q),'two or more',sum(o[9]>1 for o in q))
print([ (o[0],round(o[2]),round(o[3]),o[4],o[5],o[9]) for o in out if o[9]>1])
print('8 or more still alive from before:')
for lv in(20,24):
    for lo,hi in((0,30),(30,60),(60,400)):
        q=[o for o in out if o[1]==lv and lo<=o[3]<hi and o[4]>=8]
        if q: print(' ',lv,f'{lo}-{hi} yd',len(q),'damage on the way over before %.2f'%S.median(o[7]/max(1,o[6]) for o in q),'after %.1fM'%(S.median(o[8] for o in q)/1e6),'with a death',sum(o[9]>0 for o in q),'two or more',sum(o[9]>1 for o in q))
