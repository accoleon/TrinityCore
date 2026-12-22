"""feast.py PKL...: each Feast of Misery 1238687 at a member other than the tank (its five ticks 1238725): health at the first tick, maximum health, the loss to the ticks and to other sources, the damage the ticks lost to reductions, absorbs; the deaths with their last 7 s."""
import pickle,sys,collections as C,statistics as st
M=[];kills=[];MAX=C.defaultdict(list)
for f in sys.argv[1:]:
    for k in pickle.load(open(f,'rb')).values():
        tk=C.defaultdict(list)
        for t,g,d in k['rows']['damage.taken']:
            tk[g].append((t,d))
            if g in k['members']:MAX[k['level'],k['members'][g]].append(d['max_hp'])
        dt=[(t,g) for t,g,_ in k['rows'].get('death.died',[])]
        for g,v in tk.items():
            if k['members'].get(g) in(None,'Brewmaster'):continue
            F=[(t,d) for t,d in v if d.get('spell')==1238725];i=0
            while i<len(F):
                j=i
                while j<len(F) and F[j][0]-F[i][0]<6 and F[j][1]['source_guid']==F[i][1]['source_guid']:j+=1
                a=F[i][0];w=F[i:j];mx=w[0][1]['max_hp'];pre=w[0][1]['hp']+w[0][1]['health_removed']
                oth=[(t,d) for t,d in v if a-.1<=t<=a+4.6 and d.get('spell')!=1238725]
                died=any(gg==g and a<=t<=a+5.5 for t,gg in dt)
                M.append(dict(p=k['name'],lv=k['level'],run=f.split('/')[-1],at=a,s=k['members'][g],mx=mx,pre=pre/mx,fe=sum(d['health_removed'] for _,d in w)/mx,ot=sum(d['health_removed'] for _,d in oth)/mx,ab=sum(d['absorbed'] for _,d in w)/mx,red=1-sum(d['damage']+d['absorbed'] for _,d in w)/(309333*(1 if k['level']==24 else .683)*len(w)),n=len(w),died=died,on=C.Counter((d.get('source') or '?')+' '+str(d.get('spell') or d['kind']) for _,d in oth)))
                i=j
for lv in(20,24):
    for s in('Arms','Feral','Outlaw','Restoration'):
        q=[m for m in M if m['lv']==lv and m['s']==s];full=st.quantiles(MAX[lv,s],n=20)[-1]
        if not q:continue
        x=lambda n,q=q:st.median(m[n] for m in q)
        print('+%d %-11s n %3d deaths %2d (%.1f%%) | usual max %.2fM, at a Feast median %.2f of it, under 0.9: %.0f%% | health before %.2f, under 0.85: %.0f%% | Feast takes %.2f others %.2f absorbed %.2f | reduction median %.2f, a quarter or more in %.0f%%'%(lv,s,len(q),sum(m['died'] for m in q),100*sum(m['died'] for m in q)/len(q),full/1e6,st.median(m['mx']/full for m in q),100*sum(m['mx']<.9*full for m in q)/len(q),x('pre'),100*sum(m['pre']<.85 for m in q)/len(q),x('fe'),x('ot'),x('ab'),x('red'),100*sum(m['red']>=.25 for m in q)/len(q)))
print()
for m in M:
    if m['died']:
        full=st.quantiles(MAX[m['lv'],m['s']],n=20)[-1]
        print(m['run'],m['p'],'+%d'%m['lv'],'%.0f s'%m['at'],m['s'],'max %.2f of usual, health %.2f, %d ticks took %.2f, others %.2f, absorbed %.2f, reduction %.2f'%(m['mx']/full,m['pre'],m['n'],m['fe'],m['ot'],m['ab'],m['red']),dict(m['on'].most_common(3)))
