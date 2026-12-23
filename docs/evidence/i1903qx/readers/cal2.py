import pickle,collections as C,math,re
for name in('joins.pkl','joinsqf.pkl'):
    J=pickle.load(open('/tmp/qx/'+name,'rb'))
    for lv in(20,24):
        q=[]; seen=set()
        for o in J:
            if o['lv']!=lv or o['chance'] is None or o['boss'] : continue
            k=(o['key'],round(o['t']/6))
            if k in seen: continue
            seen.add(k); q.append(o)
        E=C.Counter();O=C.Counter()
        for o in q:
            for nm,r,p in re.findall(r'(\w+):(\w):[^:]*:[^:]*:(\d+)%',o['mem']): E[r]+=-math.log1p(-min(int(p),99)/100)
            for d in o['died'][:1]: O['t' if d[1]=='Blood' else 'h' if d[1]=='Holy' else 'd']+=1
        c=[o for o in J if o['lv']==lv and not o['boss']]
        jn=[o for o in c if any(x[3]!='summon' for x in o['extra'])]
        print(name,lv,'gathers',len(q),'expected first deaths by role',{k:round(v,1) for k,v in E.items()},'first deaths',dict(O),'| pulls',len(c),'with joiners',len(jn),'deaths there',sum(len(o['died']) for o in jn),'elsewhere',sum(len(o['died']) for o in c if o not in jn), 'by ghoul',sum(any(x[3]=='ghoul' for x in o['extra']) for o in c))
