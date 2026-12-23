from replay import *
E=pickle.load(open('ends.pkl','rb')); A=pickle.load(open('replay.pkl','rb')); sess=C.defaultdict(list); lines=[]
def proj(r,tg,delay,keep):
    """after the change, the packs above `keep` arriving `delay` seconds later"""
    key=r['s']+r['k']; old={m:F['MH'][key,m] for m in R5}; pools={m:r['hp'].get(m,1.) for m in R5} if r['beside'] else None
    for i,m in enumerate(R5):
        L.raise_(i,0.,0.); e=E.get((r['s'],r['k'],round(r['t'],2),m))
        if not e: continue
        now,last,sec=e; F['MH'][key,m]=now if r['beside'] and now>last else last
        if r['beside'] and now>last: L.raise_(i,sec,now-last)
    d=r['d']; w=walk(r,tg); w=[x[:5]+[x[5]+(delay if x[8]>keep and not x[6] else 0)]+x[6:] for x in w]
    # later packs are brought to a fight that runs: they hit from their arrival on
    w=[x[:6]+[1 if x[8]>keep else x[6]]+x[7:] for x in w]
    x=project(L,key,d,w,d['proj_draw_s'],lust=d['lust'],pools=pools)
    for i in range(5): L.raise_(i,0.,0.)
    F['MH'].update({(key,m):v for m,v in old.items()}); return x
for r,a,e in A:
    lim=r['d']['max_death_chance']
    if not(r['chance']<=lim<a['new']): continue
    tg=model_targets(r)[0]; packs=sorted({x[8] for x in tg if not x[6]}); off=H(r['chance'])-H(a['before']); base=proj(r,tg,0,99)['kill']; best=None
    for keep in range(len(packs) if not r['beside'] else len(packs),-1,-1):
        for delay in range(0,61,3):
            if keep==0 and not r['beside']: continue
            x=proj(r,tg,delay,keep)
            if 1-math.exp(-max(0,H(x['x'])+off))<=lim:
                c=x['kill']-base
                if best is None or c<best[0]: best=(c,keep,delay)
                break
    sess[r['lv'],r['s']+r['k']].append(best[0] if best else None); lines.append(f"{r['s']+r['k']} +{r['lv']} {r['t']:.0f} {r['d']['route_pulls']} beside {r['beside']} {r['chance']:.2f} -> {a['new']:.2f} (limit {lim:.2f}): "+(f"first {best[1]} packs, the rest {best[2]} s later: +{best[0]:.0f} s" if best else 'not within 60 s')+('; died '+' '.join(f'{t-r["t"]:.0f}s {m}' for t,m in r['died'][:5]) if r['died'] else ''))
print('\n'.join(lines))
for lv in(20,24):
    v=[sum(c or 60 for c in sess.get((lv,s+k),[])) for s in('qr','qz','rg') for k in(('aa','ab','ac','ad') if lv==20 else('ba','bb','bc','bd'))]
    print(f'+{lv} seconds a run: median {S.median(v):.0f} mean {S.mean(v):.0f} most {max(v):.0f}',[round(x) for x in v])
acc=[(r,a) for r,a,e in A if r['chance']<=r['d']['max_death_chance']]
for lv in(20,24):
    for nm,q in(('refused by the change',[r for r,a in acc if r['lv']==lv and a['new']>r['d']['max_death_chance']]),('still taken',[r for r,a in acc if r['lv']==lv and a['new']<=r['d']['max_death_chance']])): print(lv,nm,len(q),'with a death',sum(bool(r['died']) for r in q),'with 3 or more',sum(len(r['died'])>2 for r in q))
