"""mw.py RUN PARTY GATHER: each second from the begin: the tank, each member's place, yards from the stand, and its member_wait/party_approach/way rows"""
from common import *; from stands import gathers
run,s,i=sys.argv[1],sys.argv[2],int(sys.argv[3]); P=[v for k,v in load(run).items() if k[1]==s][0]; ro=roles(P); G={v:g for g,v in ro.items()}; q=gathers(P)[i]; S=q['S']; X=C.defaultdict(list); st=None
for t,g,k,p,x,y in P['ev']:
    if not q['b']-500<=t<=S+14000: continue
    c=(t-S)//1000
    if k=='pull.chain':
        d=json.loads(p)
        if d['result']=='stand_plan': st=(d['x'],d['y'])
        if d['result']=='member_wait': X[c].append('%s:%s/%s stand%.0f walk%.0f own%s m%.0f p%.0f'%(ro[g],d['at'],d['why'],d['stand_yd'],d['walk_yd'],int(d['own_way']),d['member_sec'],d['puller_sec']))
        elif d['result']=='party_approach': X[c].append('WAIT(%.0f,%.0f) stand %.0f tank %.0f'%(d['x'],d['y'],d['stand_yd'],d['tank_yd']))
        elif d['result'] not in('ring_failed','draw_failed'): X[c].append(ro[g]+':'+d['result']+' '+str(d.get('spawn_id','')))
    elif k=='way.round': d=json.loads(p); X[c].append('%s:way %s %s'%(ro[g],d['result'],d['spawn_id']))
    elif k=='gate.use': X[c].append(ro[g]+':gate use')
    elif k=='death.died': X[c].append('DIED '+ro[g])
print('stand',st)
for c in range((q['b']-S)//1000,14):
    t=S+c*1000
    print('%+d'%c,' '.join('%s(%s)%s'%(m,','.join('%.0f'%v for v in (at(P,G[m],t) or(0,0))[:2]),'%.0f'%d2(at(P,G[m],t),st) if st else '') for m in('tank','heal','feral','arms','rogue')),X[c])
