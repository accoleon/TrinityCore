from plib import *
L=lib('01f81c805f2','base')
for s in ('aa','ab','ac','ad','ba','bb','bc'):
    lv=F['LV'][s]
    for t,d in F['DEC'][s]:
        ps=[float(x) for x in d['route_pulls'].split(',')]
        if ps[0]<25: continue
        print(s,round(t),d['route_pulls'],'+',d['beside'],'|',d['candidates'],'|',d['reason'],'draw',round(d['proj_draw_s'],1),'lust',d['lust'],'burst',round(d['burst_ready'],2))
        if d['beside']: continue
        cand={25:((25,26),(25,26,27),(25,26,27,28)),30:((30,),(30,31)),32:((32,),(32,33))}.get(int(ps[0]),())
        for c in cand:
            tg=[T(lv,ENT[x],0.,0.,None,i+1) for i,n in enumerate(c) for x in ROUTE['blood'][n]]
            r=project(L,s,d,tg,d['proj_draw_s'],lust=d['lust']); print('     ',c,len(tg),f"chance {r['x']:.2f} tank {r['tank']:.3f} oth {r['oth']:.3f} kill {r['kill']:.0f} surv {r['surv']:.0f}")
print({k:round(v/1e6,1) for k,v in F['HP'].items()}); print(F['MH'])
