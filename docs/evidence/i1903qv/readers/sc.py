import pickle,sys
from collections import defaultdict,Counter
D='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p'
for k in sys.argv[1:]:
    P=pickle.load(open(f'{D}/{k}.pkl','rb'));U={}
    dm=defaultdict(list)
    for e in P['ev']:
        p=e[4]
        if e[2]=='damage' and e[3] in('done','white') and p.get('target_entry')==244759 and p.get('target_guid'): 
            dm[p['target_guid']].append((e[0],P['mem'].get(e[1],'?')[:4],p.get('amount',0),p.get('killed')))
    tk=defaultdict(float)
    for e in P['ev']:
        if e[2]=='damage' and e[3]=='taken' and e[4].get('spell')==1235829: tk[P['mem'].get(e[1],'?')[:4]]+=e[4].get('health_removed',0)/max(1,e[4].get('max_hp',1))
    print('==',k,'cores',len(dm),'shroud taken healths',{a:round(v,1) for a,v in tk.items()},round(sum(tk.values()),1))
    for g,h in sorted(dm.items(),key=lambda x:x[1][0][0]):
        c=Counter(); 
        for t,w,a,q in h: c[w]+=a
        f={}
        for t,w,a,q in h: f.setdefault(w,round(t-h[0][0],1))
        print('  %7.1f life %5.1f killed %s sum %.1fM'%(h[0][0],h[-1][0]-h[0][0],any(x[3] for x in h),sum(c.values())/1e6),{w:(round(a/1e6,1),f[w]) for w,a in c.most_common()})
