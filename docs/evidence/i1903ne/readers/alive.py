import pickle,collections as C,statistics as S
R=pickle.load(open('refs.pkl','rb')); N={241812:'The Hoardmonger',244100:'Sentinel of Winter',246404:'Nalorakk'}
rows=[]
for r in sorted(R,key=lambda r:(r['lv'],r['run'])):
    dead={(i,k):t for t,i,k in r['edeaths']}
    for boss,a,b,ok in r['bosses']:
        # first strike on the boss inside the pull
        bu=[u for u in r['U'].values() if u['entry']==boss]; T=min((t for u in bu for t,*_ in u['ev'] if a-5<=t<=b),default=a)
        com=[];after=[]
        for k,u in r['U'].items():
            if u['entry']==boss or not u['ev']: continue
            f=u['ev'][0][0]; l=max(u['ev'][-1][0],0); mx=max((e[3] or 0) for e in u['ev'])
            if l<=T+0.5 or f>b: continue
            hp=[e for e in u['ev'] if e[2] is not None and e[3]]
            bef=[e for e in hp if e[0]<=T]; h=100*bef[-1][2]/bef[-1][3] if bef else 100
            dam=sum(e[1] for e in u['ev'] if T<=e[0]<=b)
            hits=[x for x in u['hit'] if T<=x[0]<=b]
            if mx<3e6 and dam<3e6: continue
            row=dict(run=r['run'],lv=r['lv'],boss=boss,T=T,L=b-T,entry=u['entry'],name=u['name'],first=f-T,last=min(l,b)-T,hp=h,mx=mx,dam=dam,tank=sum(x[2] for x in hits if x[1]),oth=sum(x[2] for x in hits if not x[1]),start=[(e[6],e[7]) for e in u['ev'] if e[6] is not None][:1])
            (com if f<=T else after).append(row)
        rows+=com+after
        print(f"\n+{r['lv']} {r['run']} {N[boss]} at {T:.0f}s for {b-T:.0f}s {'kill' if ok else 'WIPE'}; player deaths in the pull {sum(T<=t<=b for t,_ in r['deaths'])}; carried damage {sum(x['dam'] for x in com)/1e6:.0f}M")
        for lab,v in(('alive at the pull',com),('later',after)):
            g=C.defaultdict(list)
            for x in v: g[(x['name'],x['entry'])].append(x)
            for (n,e),x in sorted(g.items(),key=lambda kv:min(y['first'] for y in kv[1])):
                print(f"  {lab:17s} {len(x)}x {n} {e} first {min(y['first'] for y in x):.0f}..{max(y['first'] for y in x):.0f} hp% {'/'.join('%.0f'%y['hp'] for y in x[:8])} last {'/'.join('%.0f'%y['last'] for y in x[:8])} dmg {sum(y['dam'] for y in x)/1e6:.0f}M; tank {sum(y['tank'] for y in x)/1e6:.1f}M others {sum(y['oth'] for y in x)/1e6:.1f}M")
pickle.dump(rows,open('rows.pkl','wb'))
