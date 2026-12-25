from split import *
import sqlite3
db=sqlite3.connect("/tmp/ng/nk.sqlite"); O=pickle.load(open("/tmp/ng/nk.pk","rb")); SW={432616,441590}
cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
def src(gains,sp,aw,sw):
    c=Counter()
    for t in gains:
        if any(0<=t-x<.35 for x in aw): c['wings']+=1
        elif any(0<=t-x<.35 for x in sp): c['spender']+=1
        elif any(0<=t-x<.2 for x in sw): c['sacred weapon']+=1
        else: c['other']+=1
    return dict(c)
for run in("24460440","24953478"):
    r=M.resolve_ref(run,cache); r=r[0] if isinstance(r,tuple) else r; R=refside(run); N=R['names']; m=next(x for x,s in R['members'].items() if s=="Paladin-Holy")
    g=[r.fs(e['timestamp']) for e in r.events("Buffs","Friendlies",-7,600) if e.get('targetID')==m and e['abilityGameID']==414193 and e['type'] in('applybuff','applybuffstack')]
    sp=[c[0] for c in R['casts'] if c[1]==m and nm(c[2],N) in('Word of Glory','Shield of the Righteous','Light of Dawn')]; aw=[c[0] for c in R['casts'] if c[1]==m and c[2]==31884]
    H=[h for h in R['hits'] if h[1]==m and h[2]==432616 and h[0]<600]; sw=[h[0] for h in H]
    print(run,'log gains',len(g),src(g,sp,aw,sw),'spenders',sum(x<600 for x in sp),'weapon hits',len(sw))
    S=set(R['members'].values())
    for o in O:
        if set(o['members'].values())!=S: continue
        m=next(x for x,s in o['members'].items() if s=="Paladin-Holy"); last=0; g=[]
        for t,w,st in db.execute("select t,what,stacks from member_aura where guid=? and spell=414193 order by t,id",(m,)):
            st=0 if w==2 else (st or 1)
            if st>last or w==0: g.append((t-o['start'])/1000)
            last=st
        sp=[c[0] for c in o['casts'] if c[1]==m and nm(c[2],N) in('Word of Glory','Shield of the Righteous','Light of Dawn')]; aw=[c[0] for c in o['casts'] if c[1]==m and c[2]==31884]; sw=[h[0] for h in o['hits'] if h[1]==m and h[2]==432616]
        print('  ',o['label'],'gains',len(g),src(g,sp,aw,sw),'spenders',len(sp),'weapon hits',len(sw))
