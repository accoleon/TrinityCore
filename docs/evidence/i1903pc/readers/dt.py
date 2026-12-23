# every member death outside a boss encounter: the blow, its first sign, what the member did, what it had ready
import sys; sys.path.insert(0,'readers'); sys.dont_write_bytecode=True
import mj
for s in('no','nb','mj'):
    for P in mj.load('pk/'+s):
        ev=P['ev']
        for i,e in enumerate(ev):
            if not(e[2]=='death' and e[3]=='died') or not P['mem'].get(e[1]): continue
            t=e[0]
            if any(a<=t<=(b or 1e9)+3 for _,a,b,*_ in P['enc']): continue
            hits=[x for x in ev[max(0,i-600):i+40] if x[1]==e[1] and x[2]=='damage' and x[3]=='taken' and t-4<x[0]<=t+0.05]
            if not hits: print(s,P['s'],'%.1f'%t,P['mem'][e[1]],'no hits'); continue
            h=hits[-1]; d=h[4]; sh=(d['damage'])/d['max_hp']
            if sh<.5: continue
            bg=[x for x in ev[max(0,i-1500):i] if x[2]=='timeline' and x[3]=='enemy_cast_begin' and x[4].get('spell')==d['spell'] and h[0]-7<x[0]<h[0]] if d['spell'] else []
            sign='%.1f'%(h[0]-bg[-1][0]) if bg else '-'
            tank=mj.role(P['mem'][e[1]])=='tank'
            before=(d['hp']+d.get('health_removed',d['damage']))/d['max_hp']
            acts=[(x[2]+'.'+x[3]+':'+str(x[4].get('spell') or x[4].get('what') or x[4].get('why') or '')) for x in ev[max(0,i-1500):i] if x[1]==e[1] and h[0]-3<x[0]<=h[0] and x[2] not in('damage','heal','metrics','timeline','facing','pull','step','spacing','energize')]
            print(s,P['s'],'%.1f'%t,P['mem'][e[1]],'+%s'%P['lv'],d['source'],d['spell'],'blow %.2f before %.2f sign %s'%(sh,before,sign),'|',' '.join(acts)[-260:])
