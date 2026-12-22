import pickle,collections
A=[r for r in pickle.load(open('/tmp/i1903es/ref.pkl','rb')) if r['level']>=17]; A.sort(key=lambda r:-r['level'])
DEF={108271:'Astral Shift',198103:'Earth Elemental',58875:'Spirit Walk',108270:'Stone Bulwark',2645:'Ghost Wolf',79206:"Spiritwalker's Grace",192063:'Gust of Wind',6262:'Healthstone'}
for r in A:
    H=[x for x in r['hits'] if x['tgt']==r['healer']]; m=r['end']/60
    print('=====',r['id'],'+%d'%r['level'],'min',round(m,1),'max hp',collections.Counter((x['mx'] or 0)//10000 for x in H).most_common(8))
    c=collections.defaultdict(list)
    for x in H: c[(x['name'],x['src'])].append(x)
    for k,v in sorted(c.items(),key=lambda kv:-sum(x['amt']+x['abs'] for x in kv[1]))[:14]:
        L=[(x['amt']+x['abs'])/(x['mx'] or 1.2e6) for x in v]
        print(f"  {k[0]} / {k[1]}: {len(v)} hits {len(v)/m:.2f}/min taken+abs med {sorted(L)[len(L)//2]:.2f} max {max(L):.2f}, absorbed {sum(x['abs'] for x in v)/max(1,sum(x['amt']+x['abs'] for x in v)):.0%}, lowest hp after {min((x['hp'] or 0)/(x['mx'] or 1) for x in v):.0%}")
    print('  casts',[(round(t),DEF.get(s,n),round(100*(hp or 0)/(mx or 1))) for t,ty,s,n,hp,mx,tg in r['casts'] if ty=='cast' and (s in(108271,198103,58875,108270,6262) or 'otion' in (n or '') or 'ealthstone' in (n or '') or 'Bulwark' in (n or '')or 'Elemental' in (n or '')and s not in(188389,))])
    big=sorted(H,key=lambda x:-(x['amt']+x['abs']))[:12]
    for x in sorted(big,key=lambda x:x['t']): print(f"    {x['t']:.1f} {x['name']} {x['src']} un={x['un']//1000} net={x['amt']//1000} abs={x['abs']//1000} hp after={100*(x['hp'] or 0)/(x['mx'] or 1):.0f} max={x['mx']} AS={'108271' in (x['buffs'] or '')} buffs={x['buffs']}")
