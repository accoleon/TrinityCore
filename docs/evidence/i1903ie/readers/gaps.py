"""gaps.py DB RUN SFX..: to route pull 12 dead (p12 from rounds pickle): fights (damage by/to members, joined 3 s) and gaps with what was said in them"""
import sys,json,collections as C,re
sys.argv,a=sys.argv[:3],sys.argv[3:]
from lib import *
P12={}
for l in open('rounds-%s.txt'%('r4' if 'r4' in sys.argv[1] else 'r5')):
    x=l.split(' | ')
    if len(x)>8 and x[1].startswith('+'):P12[x[0]]=float(x[4])
summ=[]
for p in parties(sys.argv[1],int(sys.argv[2]),a or None):
    e=P12[p['s']]; ev=[x for x in p['ev'] if x[0]<=e+1]
    F=[]
    for t,g,k,pl,x,y in ev:
        if k in('damage.done','damage.taken','damage.white') and not('"target_entry":0,' in pl and k=='damage.done'):
            if k=='damage.taken' and '"source_entry":0' in pl: continue
            if F and t-F[-1][1]<=3:F[-1][1]=t
            else:F.append([t,t])
    F=[f for f in F if f[1]-f[0]>1]
    fight=sum(b-a for a,b in F); prev=0; print('==',p['s'],'p12',e,'fight %.0f gap %.0f'%(fight,e-fight))
    summ.append((p['s'],e,fight,e-fight,len(F)))
    for a_,b_ in F+[[e,e]]:
        if a_-prev>5:
            w=C.Counter()
            for t,g,k,pl,x,y in ev:
                if prev<t<=a_ and k in('pull.leftover','pull.pull','pull.capacity','controller.order','recovery.call','pull.hold_spot','death.died','death.revived','wipe.wipe','gate.called','gate.pick','gate.errand','gate.done','pull.approach','pull.walk_plan','lead.regroup','recovery.resume','death.held','pull.patrol_stand','way.round','lead.hold'):
                    d=J(pl); w[k+':'+str(d.get('result',''))+'/'+str(d.get('why',d.get('reason',d.get('kind',''))))]+=1
            print('  gap %.0f-%.0f (%.0f)'%(prev,a_,a_-prev),dict(w.most_common(9)))
        if b_>a_:print('  FIGHT %.0f-%.0f (%.0f)'%(a_,b_,b_-a_))
        prev=b_
for s in summ:print('%s p12 %.0f fight %.0f gap %.0f fights %d'%s)
