from g import *
import collections as C
N={115203:'Fort',1241059:'CelInf',322507:'CelBrew',132578:'Niuzao',122278:'Dampen',122783:'Diffuse',119582:'Purify',115399:'BOB',121253:'Keg',205523:'BoK',322729:'SCK',115181:'BoF',116847:'RJW',325153:'EK',100780:'TP',322101:'EH',115546:'Provoke',116841:'Lust',119381:'Sweep'}
for q in gathers(1):
    R=q['R'];t0=q['t0'];tk=q['tank'];D=q['deaths'];fd=D[0][0] if D else t0+60
    reg=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='regroup' and t>=t0]
    reg=reg[0] if reg else t0
    e=reg+25
    P=C.defaultdict(list); seen=C.defaultdict(lambda:-9)
    for t,g,k,x,y,d in R:
        if g!=tk or not t0-3<=t<=e: continue
        if k in('rotation.cast_verified','cooldown.cast') and d['spell'] in N:
            if t-seen[d['spell']]>1: P[N[d['spell']]].append(round(t-t0,1))
            seen[d['spell']]=t
        if k in('consumable.used','trinket.used'): P[d['name'][:14]].append(round(t-t0,1))
    hp={}
    hit=C.Counter();n=0;stag=[]
    for t,g,k,x,y,d in R:
        if g==tk and k=='damage.taken' and t0<=t<=e:
            hp[int((t-t0)//4*4)]=min(hp.get(int((t-t0)//4*4),999),round(100*(d['hp'])/max(1,d['max_hp'])))
    def loss(a,b):
        s=C.Counter()
        for t,g,k,x,y,d in R:
            if g==tk and k=='damage.taken' and a<=t<b:
                nm={'melee':'melee'}.get(d['kind'],d['spell'])
                s['swings' if d['kind']=='melee' else 'x']+=1
                if d['kind']=='melee' and d['damage']+d['absorbed']+d['staggered']>0: s['hits']+=1
                s['rem_%s'%nm]+=d['health_removed']; s['REM']+=d['health_removed']; s['ORIG']+=d['original']
        return s
    a,b=loss(t0,reg),loss(reg,min(e,fd))
    f=lambda s,L:'swings %d hit %d REM %.0fk/s melee %.0f stag %.0f'%(s['swings'],s['hits'],s['REM']/L/1e3,s['rem_melee']/L/1e3,s['rem_124255']/L/1e3)
    print(q['run'],q['party'],'regroup %.1f'%(reg-t0),'fd',(round(fd-t0,1),q['p']['members'][D[0][1]]) if D else '-','\n   minhp/4s',[hp.get(i) for i in range(0,int(e-t0),4)],'| draw',f(a,max(1,reg-t0)),'| stand',f(b,max(1,min(e,fd)-reg)))
    print('   ',{k:v for k,v in P.items() if k in('Fort','CelInf','CelBrew','Niuzao','Dampen','Diffuse','Purify','BOB','EH') or k[0:3] not in('Keg','BoK','SCK','BoF','TP')})
