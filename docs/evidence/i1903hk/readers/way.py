# the way lane's rows by result, and per answer the time it owned the member: way.py <pickle>
import pickle,sys,collections as C
names,rows=pickle.load(open(sys.argv[1],'rb'));c=C.Counter();ms=C.defaultdict(list)
for t,g,k,x,y,z,d in rows:
    if k=='way.round':
        c[d['result'],d['walk'],d['spawn_id']]+=1
        if d['result'] in('clear','too_long','gave_up','into','moved','target_gone'):ms[d['result']].append(d['ms'])
        if len(sys.argv)>2:print(t//1000%100000,names[g],{a:(round(b,1) if isinstance(b,float) else b) for a,b in d.items() if a not in('group','instance_id')})
for k,v in c.most_common(40):print(v,*k)
for k,v in ms.items():v.sort();print(k,len(v),'owned ms median',v[len(v)//2],'worst',v[-1])
