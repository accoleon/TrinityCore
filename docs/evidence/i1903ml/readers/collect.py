"""collect.py WORKDIR : every boss pull of the stored parties and of the logged +24 runs, one row a member: idle stretches, positions, damage taken, the
member's own rows. WORKDIR holds ks.sqlite, ky.sqlite and t/{lc,kp,lg}.sqlite (RAW-WINDOWS.md); writes bosses.pkl there."""
import bisect,collections as C,json,math,pickle,sqlite3,sys
from pathlib import Path
W=Path(sys.argv[1]); sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'i1903mg/readers'))
import gaps as G
mpc=G.mpc; SP={71:'Arms',261:'Subtlety',262:'Elemental',260:'Outlaw',103:'Feral',250:'Blood',65:'Holy',268:'Brewmaster',264:'Restoration'}
G.GCD.update(Blood=1.25,Holy=1.25,Brewmaster=1.0,Restoration=1.25)
BOSS=('The Hoardmonger','Sentinel of Winter','Nalorakk')
def merge(casts,sp): return sorted((s,max(e,s+G.GCD[sp],s+G.CHAN.get(a,0)),a) for s,e,a in casts)
def refs():
    cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'); R=[]
    for rid in ('26968381','26582959','26019547','26976463','27177711','27217303','27263458','27596246'):
        try:
            try: r=mpc.resolve_ref(rid,cache)
            except mpc.Fail:
                d=json.load(open(G.ROOT/f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json')); r=mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}",cache)
            pl=r.players(); end=r.fs(r.end_ms) if r.end_ms else 2400; act,ab=r.master(); dm=mpc.ref_player_damage(r,0,end)
            ev=[e for e in r.events('Casts','Friendlies',0,end) if e.get('sourceID') in pl and e['type'] in('cast','begincast')]
            taken=r.events('DamageTaken','Friendlies',0,end,check=False); pos=r.positions()
        except mpc.Fail as e: print('skip',rid,str(e)[:160]); continue
        ts=C.defaultdict(list); bid={}
        for g,v in dm.items():
            for x in v:
                n=act[int(x[5].split('.')[0])].get('name')
                if n in BOSS: ts[n].append(x[0]); bid[n]=x[5]
        for n,v in ts.items():
            lo,hi=min(v),max(v); inv={k:(q if q.endswith('.0') or '.' in q else q) for k,q in bid.items()}
            for g,i in pl.items():
                sp=i['spec'].split('-')[-1]; sp='Blood' if i['spec'].startswith('DeathKnight') else sp
                beg={};cs=[]
                for e in ev:
                    if e['sourceID']!=g: continue
                    t=r.fs(e['timestamp']);a=e['abilityGameID']
                    if e['type']=='begincast': beg[a]=t; continue
                    if a not in G.ONGCD: continue
                    st=beg.pop(a,None); cs.append((st if st and t-st<4 else t,t,a))
                if sp not in G.GCD: continue
                P=[(q[0],q[1],q[2],q[4],q[5]) for q in pos.get(f'{g}.0',[]) if lo-5<=q[0]<=hi+5]
                B=[(q[0],q[1],q[2]) for q in pos.get(bid[n],[]) if lo-5<=q[0]<=hi+5]
                tk=[(r.fs(e['timestamp']),ab.get(e.get('abilityGameID'),str(e.get('abilityGameID'))),e.get('abilityGameID'),e.get('amount',0)+e.get('absorbed',0),e.get('amount',0),e.get('maxHitPoints') or 0) for e in taken if e.get('targetID')==g and e['type']=='damage' and lo<=r.fs(e['timestamp'])<=hi]
                R.append(dict(side='log',run=rid,boss=n,spec=sp,lo=lo,hi=hi,alive=[(lo,hi)],casts=merge(cs,sp),pos=P,bpos=B,taken=tk,dmg=sum(x[2] for x in dm[g] if lo<=x[0]<=hi),ev=[],mhp=max([q[4] for q in P] or [0])))
    return R
def ours():
    R=[]
    for db in ('ks.sqlite','ky.sqlite','t/lc.sqlite','t/kp.sqlite','t/lg.sqlite'):
        q=sqlite3.connect(f'file:{W/db}?mode=ro',uri=True); o=lambda s,*a:q.execute(s,a).fetchall()
        builds=dict(o('select run_id,build from run'))
        for eid,run,inst,n,a,b,res in o("select id,run_id,instance_id,name,opened_ms,ended_ms,result from encounter where result!='interrupted' and ended_ms-opened_ms>30000"):
            mem=o('select guid,spec,name from encounter_player where encounter=?',eid); ids=','.join(str(m[0]) for m in mem)
            died=[(t,g) for t,g,p in o(f"select t,guid,payload from event where run_id=? and feature='death' and type='died' and guid in({ids}) and t between ? and ? order by t",run,a,b)]
            # the pull is read to the second death: later the party does not play its roles
            cut=died[1][0] if len(died)>1 else b
            lev=o("select payload from event where run_id=? and feature='run' and type='keystone' and guid in(%s) and t<=? order by t desc limit 1"%ids,run,b); lev=json.loads(lev[0][0]).get('level') if lev else None
            f=lambda t:(t-a)/1000
            bp=[]
            for g,spid,name in mem:
                sp=SP.get(spid)
                if sp not in G.GCD: continue
                ev=[(f(t),ft+'.'+ty,p,x,y) for t,ft,ty,p,x,y in o("select t,feature,type,payload,x,y from event where run_id=? and guid=? and t between ? and ? and subsystem not in('Items','Guide','Debug','Travel') and not(feature='heal' and type='projection') order by t,id",run,g,a-12000,cut+3000)]
                cs=[];hold=None;tk=[];D=0;mhp=0
                for t,k,p,x,y in ev:
                    if k=='damage.taken':
                        d=json.loads(p); mhp=max(mhp,d.get('max_hp',0))
                        if 0<=t<=f(cut): tk.append((t,d.get('source'),d['spell'],d['damage']+(d.get('absorbed') or 0),d['damage'],d.get('max_hp',0)))
                    elif k=='damage.done' and 0<=t<=f(cut): D+=json.loads(p).get('amount',0)
                    elif k=='rotation.cast':
                        d=json.loads(p)
                        if d.get('what')=='face_hold': hold=(t,d['spell'])
                        elif d.get('what')=='face_hold_end' and hold:
                            if d.get('outcome')=='landed': cs.append((hold[0],t,d['spell']))
                            hold=None
                    elif k in('rotation.cast_verified','rotation.cast_unverified'):
                        d=json.loads(p)
                        if d.get('why') in mpc.NOT_CAST or d.get('spell') not in G.ONGCD: continue
                        st=t-(d.get('read_ms') or 0)/1000
                        if not any(c[2]==d['spell'] and abs(c[0]-st)<1 for c in cs[-3:]): cs.append((st,st,d['spell']))
                me=[f(t) for t,x in died if x==g and t<=cut]
                R.append(dict(side='ours',run=f'{Path(db).stem}{run}',build=builds[run],enc=eid,boss=n,level=lev,res=res,spec=sp,guid=g,lo=0,hi=f(cut),t0=a,died=me,alive=[(0,me[0] if me else f(cut))],casts=merge(cs,sp),
                    pos=[(e[0],e[3],e[4]) for e in ev if e[3] is not None],taken=tk,dmg=D,mhp=mhp,ev=[e for e in ev if e[1] not in('damage.white','heal.done','metrics.aura')]))
        print(db,len(R),flush=True)
    return R
if __name__=='__main__':
    r=refs(); print(len(r),flush=True); o=ours(); pickle.dump((r,o),open(W/'bosses.pkl','wb'))
