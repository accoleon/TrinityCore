"""two.py PKL...: first deaths (none in the 60 s before) per 30 s before The Hoardmonger by the Spirits of Hunger alive in the fight and the other creatures; and how each second Spirit came (its route pull chosen in a decide row, else met)."""
import pickle,sys,collections as C,math
S=C.Counter();E=C.Counter();who=C.defaultdict(C.Counter)
for f in sys.argv[1:]:
    for k in pickle.load(open(f,'rb')).values():
        cr={};sid={}
        for t,g,d in k['rows']['damage.done']:
            if not d['target_entry'] or d['target_entry'] in(254923,254924):continue
            c=cr.setdefault(d['target_guid'],dict(e=d['target_entry'],a=t,b=t,dead=None));c['b']=t
            if d['killed']:c['dead']=t
        ip={}
        for t,g,d in k['rows'].get('pull.engaged',[]):
            if d['entry']==245855:sid[d['guid']]=d['spawn_id'];ip.setdefault(d['guid'],d['in_pack'])
        boss=min([c['a'] for c in cr.values() if c['e']==241812],default=9e9);end=min(boss,1100)
        dt=[t for t,_,_ in k['rows'].get('death.died',[])];fd=[t for i,t in enumerate(dt) if (i==0 or t-dt[i-1]>60) and t<end]
        V=list(cr.values())
        def at(t):
            a=[c for c in V if c['a']<=t<=(c['dead'] or c['b'])];return min(2,sum(c['e']==245855 for c in a)),sum(c['e'] not in(245855,245567) for c in a)
        lab=lambda t:(lambda q:(k['level'],q[0],'0-5' if q[1]<=5 else '6-11' if q[1]<=11 else '12+'))(at(t))
        for s in range(int(end)):
            if any(s-60<t<=s for t in dt):continue
            q=at(s)
            if q==(0,0):continue
            S[lab(s)]+=1
        for t in fd:E[lab(t-1)]+=1
        sp=sorted((c['a'],c['dead'] or c['b'],q) for q,c in cr.items() if c['e']==245855 and c['a']<boss)
        for i,(a,b,q) in enumerate(sp):
            if any(x[0]<=a<=x[1] for x in sp[:i]):who[k['level']][sid.get(q),'chosen' if ip.get(q) else 'met']+=1
for lv in(20,24):
    for n in(0,1,2):
        print('+%d'%lv,['no Spirit','one Spirit','two or more'][n],' | '.join('%s others %d/%d s = %.0f%% in 30 s'%(b,E[lv,n,b],S[lv,n,b],100*(1-math.exp(-30*(E[lv,n,b]+.5)/(S[lv,n,b]+30)))) for b in('0-5','6-11','12+')),'| all %d/%d = %.0f%%'%((lambda e,s:(e,s,100*(1-math.exp(-30*e/max(s,1)))))(sum(E[lv,n,b] for b in('0-5','6-11','12+')),sum(S[lv,n,b] for b in('0-5','6-11','12+')))))
    print('   a Spirit that came while another was fought:',dict(who[lv]))
