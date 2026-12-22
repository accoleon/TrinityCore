"""dum.py LABEL: per ability hits, damage per hit, casts a minute and Ironfur uptime of the staged Guardians in the two windows, beside the log."""
import sqlite3,json,sys,collections as C
W='/home/accoleon/wowmidnight-runtime/tmp-lv/'
m={a.split()[0]:int(a.split()[1]) for a in open(W+'win-%s.txt'%sys.argv[1])}
c=sqlite3.connect('file:/home/accoleon/wowmidnight/stacks/active/i1903lv/logs/worldserver/bots-events.sqlite?mode=ro',uri=True)
r=sqlite3.connect(W+'ref.sqlite')
g={a:b for a,b in c.execute("select guid,name from bot") if b.startswith('Brelgeif')}
N={77758:'Thrash',192090:'Thrash bleed',164812:'Moonfire',33917:'Mangle',6807:'Maul',1301157:'Rampant Thorn',414613:'Lunar Beam',1270292:'Lunar Beam target',1308093:"Spirit's Wrath",1270065:'Vicious Brambles',197626:'Starsurge',0:'swing',372505:"Ursoc's Fury",1278800:'Natural Resilience',385787:'Matted Fur',22842:'Frenzied Regeneration',227034:"Nature's Guardian",371982:'After the Wildfire',204069:'Lunar Beam heal',425206:'Boundless Moonlight',8936:'Regrowth',474683:"Aessina",192081:'Ironfur',8921:'Moonfire cast',102558:'Incarnation',204066:'Lunar Beam cast',22812:'Barkskin',61336:'Survival Instincts',213764:'Swipe',5487:'Bear Form',1269658:'Wild Guardian'}
def win(a,b,bots,title):
    H=C.Counter();D=C.defaultdict(list);K=C.Counter();A=C.defaultdict(list);T=0
    for q,k,p in c.execute("select guid,feature||'.'||type,payload from event where t between ? and ? and subsystem in('Combat','Rotation')",(a,b)):
        if q not in g or g[q][-1] not in bots: continue
        d=json.loads(p)
        if k in('damage.done','heal.done'): D[(k[:4],d.get('spell') or 0)].append(d.get('amount',0)+(d.get('overheal',0) if k[0]=='h' else 0))
        elif k=='damage.taken':
            H['original']+=d.get('original',0); H['absorbed']+=d.get('absorbed',0); H['removed']+=d.get('health_removed',0); H[d.get('outcome')]+=1
            T+=d.get('amount',0)
            for x in filter(None,(d.get('absorbs')or '').split(',')): s,v=x.split(':')[:2]; A[int(s)].append(int(v)); 
        elif 'cast' in k: K[(k,d.get('spell'))]+=1
    n=len(bots); s=(b-a)/1000; tot=sum(sum(v) for (k,_),v in D.items() if k=='dama')
    print('==',title,'bots',bots,'%.0f s'%s,'dps %.0fk'%(tot/s/n/1000))
    for (k,sp),v in sorted(D.items(),key=lambda x:-sum(x[1])):
        L=[(json.loads(j).get('amount',0)+json.loads(j).get('absorbed',0)+json.loads(j).get('overheal',0)) for j, in r.execute("select js from ev where side=? and ab=?",('source:DamageDone' if k=='dama' else 'target:Healing',sp or 1))]
        L=[x for x in L if x]
        lm=sum(L)/len(L) if L else 0; mm=sum(v)/len(v)
        print(' ',k,sp,N.get(sp,'?'),'n',len(v),'mean %.0f'%mm,'share %.1f%%'%(100*sum(v)/tot if k=='dama' else 0),'log mean %.0f'%lm,'ratio %.2f'%(mm/lm) if lm else '')
    for sp,v in A.items(): print('  absorb',sp,N.get(sp,'?'),'n',len(v),'sum',sum(v))
    print('  taken',dict(H))
    up=0
    for q in g:
        if g[q][-1] not in bots: continue
        e=a
        for t,p in c.execute("select t,payload from event where guid=? and t between ? and ? and subsystem='Rotation' and type='cast_verified' or guid=? and t between ? and ? and feature='rotation' and type='cast_verified' order by t",(q,a,b,q,a,b)):
            if json.loads(p).get('spell')==192081: up+=max(0,min(t+9000,b)-max(t,e)); e=max(e,t+9000)
    print('  Ironfur uptime %.0f%% (9 s a cast; the log, by its buff events, 89%%)'%(100*up/n/(b-a)))
    ks=C.Counter()
    for (k,sp),v in K.items(): ks[k]+=v
    print('  cast events',dict(ks)); best=[k for k in ks if k.endswith('verified') and 'un' not in k] or list(ks)[:1]
    if best: print('  casts/min',{N.get(sp,sp):round(v*60/s/n,1) for (k,sp),v in K.most_common(40) if k==best[0]})
win(m['dummies'],m['dummies-end'],'ab','one dummy'); win(m['dummies'],m['dummies-end'],'cd','eight dummies'); win(m['group'],m['group-end'],'abcd','six creatures')
