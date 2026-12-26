# damage by member in the gather's fight, ours against the log, from the stand on
import sys,sqlite3,json,collections as C,importlib.util,importlib.machinery
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
r=mc.resolve_ref('23351536',mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')); pl=r.players(); own=r.owner()
B=[(0,15),(15,30),(30,45),(45,61)]
def show(n,rows,tot): print(n,{k:[round(v/1e6,1) for v in x] for k,x in rows.items()},'sum',round(tot/1e6,1))
R=C.defaultdict(lambda:[0]*len(B)); tot=0
for e in r.events('DamageDone','Friendlies',check=False):
    t=r.fs(e['timestamp'])-114.5; i=own.get(e.get('sourceID'),e.get('sourceID'))
    if i not in pl or not 0<=t<=61: continue
    a=(e.get('amount') or 0)+(e.get('absorbed') or 0)
    for n,(x,y) in enumerate(B):
        if x<=t<y: R[pl[i]['spec'].split('-')[-1]][n]+=a; tot+=a
show('log',R,tot)
N={264:'RSham',62:'Arcane',261:'Sub',104:'Guard',71:'Arms'}
for a in sys.argv[1:]:
    db,k,stand=a.split(':'); d=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
    rn,i,st=d.execute('select run_id,instance_id,started_ms from keystone_run where id=?',(k,)).fetchone()
    R=C.defaultdict(lambda:[0]*5); tot=0
    for g,sp in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,)).fetchall():
        for t,am in d.execute('select t,amount+coalesce(absorbed,0) from damage_done where run_id=? and guid=? and t between ? and ?',(rn,g,st+float(stand)*1000,st+(float(stand)+85)*1000)):
            u=(t-st)/1000-float(stand); n=next((n for n,(x,y) in enumerate(B) if x<=u<y),4); R[N[sp]][n]+=am or 0; tot+=am or 0
    show(a[-20:],R,tot)
