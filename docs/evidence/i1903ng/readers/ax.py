from split import *
db=__import__('sqlite3').connect("/tmp/ng/new.sqlite"); new={o['label']:o for o in pickle.load(open("/tmp/ng/new.pk","rb"))}
R={}
for l in('aa','ag','ad'):
    o=new[l]; m=next(x for x,q in o['members'].items() if q=='Shaman-Enhancement'); a=stack0(o['hits']); s=o['start']
    R[l]={}
    for t,sp,w,st,d in db.execute("select t,spell,what,stacks,duration_ms from member_aura where run_id=? and guid=? and t between ? and ? order by t",(o['run'],m,s-30000,s+(a+60)*1000)): R[l].setdefault(sp,[]).append((round((t-s)/1000,1),w,st,d))
    # crit per 5 s
    print(l,[(t,round(100*sum(h[6] for h in o['hits'] if h[1]==m and t<=h[0]<t+5)/max(1,sum(1 for h in o['hits'] if h[1]==m and t<=h[0]<t+5)))) for t in range(0,100,5)])
for sp in (set(R['aa'])&set(R['ag']))-set(R['ad']): print('only aa,ag',sp,SP.name(sp),R['aa'][sp][:4])
for sp in set(R['ad'])-set(R['aa'])-set(R['ag']): print('only ad',sp,SP.name(sp),R['ad'][sp][:4])
