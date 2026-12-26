"""ourrogue.py OUT NAME=DB...: every cast of our Subtlety Rogue 15 s before to 25 s after each boss's first blow and the ridge's stand, with energy, distance to the tank, creatures struck, buffs, and the burst steps with what held them."""
from logrogue import *
import json
def oload(db):
    f=f'{T}/ref/ourrogue-{os.path.basename(db)}.pkl'
    if os.path.exists(f): return pickle.load(open(f,'rb'))
    d=sqlite3.connect(f'file:{db}?mode=ro',uri=True);out=[];unit={i:(e,n) for i,e,n in d.execute('select id,entry,name from unit')}
    rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    for k,inst,s0,rt,lv in d.execute('select id,instance_id,started_ms,route,level from keystone_run where run_id=?',(rn,)).fetchall():
        M={g:(n,sp,ro) for g,n,sp,ro in d.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
        g=next((g for g in M if M[g][1]==261),None)
        if g is None: continue
        tk=next(x for x in M if M[x][2]=='tank');Tm=lambda t:(t-s0)/1000;G=','.join(map(str,M))
        S=dict(run=(lambda n:n[-3:] if n[-2]=='v' else n[-2:])(next(iter(M.values()))[0]),route=rt,level=lv,g=g,tank=tk,names={},spec={a:mc.SPEC_NAMES.get(m[1]) for a,m in M.items()},mem=M,start=s0,inst=inst)
        S['dmg']=[(Tm(t),a,u,unit.get(u,(0,))[0],sp or 0,am) for t,a,u,sp,am in d.execute(f'select t,guid,target,spell,amount+coalesce(absorbed,0) from damage_done where run_id=? and instance_id=? and guid in ({G}) and t>=? order by t',(rn,inst,s0-5000))]
        S['pos']={a:[(Tm(t),x/100,y/100) for t,x,y in d.execute('select t,x,y from member_sample where run_id=? and guid=? and t>=? order by t',(rn,a,s0-5000))] for a in M}
        S['buff']=[(Tm(t),{2:'removebuff'}.get(w,'applybuff'),sp,st) for t,sp,w,st in d.execute('select t,spell,what,stacks from member_aura where run_id=? and guid=? and t>=? order by t,id',(rn,g,s0-20000))]
        S['ev']=[(Tm(t),f,ty,json.loads(p)) for t,f,ty,p in d.execute("select t,feature,type,payload from event_row where run_id=? and guid=? and t>=? and feature in('rotation','controller','cooldown','trinket','consumable','target') order by t,id",(rn,g,s0-20000))]
        S['win']=[(Tm(t),json.loads(p)) for t,p in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='burst_window' order by t",(rn,inst))]
        # a cast shows when it is read back; read_ms earlier it went out
        S['casts']=[(e[0]-e[3].get('read_ms',0)/1000,e[3]['spell'],None,(e[3].get('power_before'),0,100),None,False,'cast') for e in S['ev'] if e[1]=='rotation' and e[2] in('cast_verified','cast_unverified')]
        S['casts']+=[(e[0],e[3]['spell'],None,None,None,False,'cast') for e in S['ev'] if e[1]=='trinket' and e[2]=='used']
        S['casts'].sort();out.append(S)
    pickle.dump(out,open(f,'wb'));return out
def oanchors(S):
    out=[];first={}
    for t,g,u,e,sp,am in S['dmg']:
        if e in BOSS and am>0: first.setdefault(e,t)
    for e,t in first.items(): out.append((t,BOSS[e]))
    rt=next((x[0] for x in S['pos'][S['tank']] if math.dist(x[1:],RIDGE)<9),None)
    if rt: out.append((rt,'Ridge'))
    return sorted(out)
def steps(S,t0):
    seen={}
    for t,f,ty,p in S['ev']:
        if ty=='order' and p.get('kind')=='burst' and -20<t-t0<40: seen[p['order_id']]=(t,p)
    out=[]
    for t,p in seen.values(): out.append(f"{p.get('spell_name') or p['action']}[w{p['window']}] due {t-t0-p['late_ms']/1000:.1f} {p['state']}{'/'+p['reason'] if p['reason'] else ''} at {t-t0:.1f} held={p['held']}")
    return out
if __name__=='__main__':
    out=open(sys.argv[1],'w')
    for a in sys.argv[2:]:
        nmdb,db=a.split('=')
        for S in oload(db):
            for t0,n in oanchors(S):
                R=rows(S,t0);D=lambda a,b,g=S['g']:sum(d[5] for d in S['dmg'] if d[1]==g and a<=d[0]-t0<b)/1e6
                print(f"\n## {nmdb}-{S['run']} {n} at key second {t0:.1f} route {S['route']}; Rogue M -5-0 {D(-5,0):.1f} 0-5 {D(0,5):.1f} 0-10 {D(0,10):.1f} 0-20 {D(0,20):.1f} | party 0-20 {sum(d[5] for d in S['dmg'] if 0<=d[0]-t0<20)/1e6:.0f}",file=out)
                for w,p in S['win']:
                    if -20<w-t0<30: print(f"   window {p['window']} {p['anchor']} {p['anchor_id']} {p['result']} at {w-t0:.1f} pack {p.get('pack')} {p.get('at_tank')}/{p.get('fighting')} of {p.get('most','')}",file=out)
                for x in steps(S,t0): print('   step',x,file=out)
                for r in R: print(f"{r[0]:6.1f} {r[1]:22} cp - en {(r[3] or ('-',))[0] if (r[3] or ('-',))[0] is not None else '-':>3}     tank {r[4]} hit {r[5]} any {r[6]} {' '.join(r[7])}",file=out)
