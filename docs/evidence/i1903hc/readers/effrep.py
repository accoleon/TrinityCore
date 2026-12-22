"""effrep.py: over eff.pkl: Effigies with a second finished cast against the rest: place, tank distance, first order, first hit, who."""
import pickle,statistics as st,collections as C
V=pickle.load(open('/tmp/hc/eff.pkl','rb'))
for lv in(20,24):
    for name,f in(('second cast finished',lambda r:len(r['f'])>=2),('one',lambda r:len(r['f'])==1),('none',lambda r:not r['f'])):
        v=[r for r in V if r['lv']==lv and f(r)]
        if not v:continue
        print('+%d %s: %d'%(lv,name,len(v)))
        for r in v if len(v)<45 and name.startswith('sec') else []:
            iss=[(round(o[0]-r['t0'],1),o[1],o[3],o[4],o[5]) for o in r['o']];is1=[o for o in iss if o[3]=='accepted'];c=r['c'];T=C.Counter()
            fh={}
            for t,g,am,sp in (c['h'] if c else []):
                s=r['mem'].get(g);fh.setdefault(s,round(t-r['t0'],1));T[s]+=am
            print('   ',r['p'],'%.0f s'%r['t0'],'(%.0f,%.0f)'%tuple(r['pos']) if r['pos'] else '','lived %.0f'%((r['dead'] or c['b'] if c else r['b'][-1])-r['t0']),'casts',len(r['f']),'death near' if r['late'] else '','| first orders',[(o[0],o[1],o[2]) for o in is1[:3]],'| first hits',fh)
