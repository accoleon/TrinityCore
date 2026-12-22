"""gaps.py OUT.pkl : idle stretches between two casts of each damage dealer, the stored parties and the +24 logs."""
import math,sys,json,pickle,collections as C,bisect,importlib.machinery,importlib.util
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path.insert(0,str(ROOT/'tools/lib')); sys.path.insert(0,str(ROOT/'dev-tools/wowdb2'))
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
import wowdb2
W=Path(__file__).parent
DB=str(ROOT/'data/dbc/enUS'); ONGCD={r['SpellID'] for r in wowdb2.open_table('SpellCooldowns',directory=DB).records if r.get('StartRecoveryTime')}
GCD={'Subtlety':1.0,'Outlaw':1.0,'Feral':1.0,'Arms':1.25,'Elemental':1.25}
CHAN={446035:4.0,227847:4.0,389774:4.0}
SP={71:'Arms',261:'Subtlety',262:'Elemental',260:'Outlaw',103:'Feral'}
def clusters(ts,gap=4.0):
    out=[]
    for t in sorted(ts):
        if out and t-out[-1][1]<=gap: out[-1][1]=t
        else: out.append([t,t])
    return out
def section(cl,bosses,targets):
    """[(lo,hi,name)]: bosses by their fight, the first four clusters of 5 creatures or more before the first boss, the rest trash."""
    out=[];first=min([b[0] for b in bosses],default=1e18);k=0
    for lo,hi,n in bosses: out.append((lo,hi,n))
    for a,b in cl:
        if any(a<hi and b>lo for lo,hi,_ in bosses):
            for lo,hi,_ in bosses:
                if a<lo-1 and b>lo: b=lo
                elif a<hi and b>hi+1: a=hi
            if b-a<6 or any(lo-1<=a and b<=hi+1 for lo,hi,_ in bosses): continue
        if b-a<8: continue
        n=len({g for t,g in targets if a<=t<=b})
        if a<first and k<4 and n>=5: k+=1; out.append((a,b,f'gather{k}'))
        else: out.append((a,b,'trash'))
    return out
def idle(casts,lo,hi,gcd):
    """casts [(start,busy_end)] -> stretches with nothing running in [lo,hi]."""
    out=[];cur=lo
    for a,b in casts:
        if b<=lo: continue
        if a>=hi: break
        if a-cur>0.05: out.append((cur,a))
        cur=max(cur,b)
    if hi-cur>0.05: out.append((cur,hi))
    return out
def minus(iv,cut):
    for c,d in cut:
        n=[]
        for a,b in iv:
            if d<=a or c>=b: n.append((a,b)); continue
            if a<c: n.append((a,c))
            if d<b: n.append((d,b))
        iv=n
    return iv
def refs():
    cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'); R=[]
    for rid in ('26968381','26582959','26019547','26976463','27177711','27217303','27263458','27596246'):
        try:
            sel=rid
            try: r=mpc.resolve_ref(rid,cache)
            except mpc.Fail:
                d=json.load(open(ROOT/f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json')); r=mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}",cache)
            pl=r.players(); end=r.fs(r.end_ms) if r.end_ms else 2400
            dm=mpc.ref_player_damage(r,0,end); ev=[e for e in r.events('Casts','Friendlies',0,end) if e.get('sourceID') in pl and e['type'] in('cast','begincast')]
        except mpc.Fail as e: print('skip',rid,str(e)[:200]); continue
        act,_=r.master(); bn={'The Hoardmonger':[], 'Sentinel of Winter':[], 'Nalorakk':[]}
        allts=[];tg=[]
        for g,v in dm.items():
            for x in v:
                allts.append(x[0]); tg.append((x[0],x[5])); n=act[int(x[5].split('.')[0])].get('name')
                if n in bn: bn[n].append(x[0])
        bosses=[(min(v),max(v),k) for k,v in bn.items() if v]; secs=section(clusters(allts),bosses,tg)
        deaths=C.defaultdict(list)
        try:
            for e in r.events('Deaths','Friendlies',0,end,check=False): deaths[e.get('targetID')].append(r.fs(e['timestamp']))
        except Exception: pass
        for g,i in pl.items():
            sp=i['spec'].split('-')[-1]
            if sp not in GCD: continue
            beg={};cs=[]
            for e in ev:
                if e['sourceID']!=g: continue
                t=r.fs(e['timestamp']);a=e['abilityGameID']
                if e['type']=='begincast': beg[a]=t
                else:
                    if a not in ONGCD: continue
                    st=beg.pop(a,None); st=st if st and t-st<4 else t
                    cs.append((st,max(t,st+GCD[sp],st+CHAN.get(a,0)),a))
            cs.sort(); ts=sorted(x[0] for x in dm[g] if x[1]==0 and not x[3]); al=sorted(x[0] for x in cs)
            dead=[]
            for t in deaths[g]:
                k=bisect.bisect(al,t+1); dead.append((t,al[k] if k<len(al) else end))
            for lo,hi,n in secs:
                w=minus([(lo,hi)],dead)
                R.append(dict(side='log',run=rid,spec=sp,sec=n,lo=lo,hi=hi,alive=sum(b-a for a,b in w),n=sum(1 for c in cs if lo<=c[0]<hi),
                    gaps=[x for a,b in w for x in idle([c[:2] for c in cs],a,b,0)],swings=[t for t in ts if lo<=t<=hi],dmg=sum(x[2] for x in dm[g] if lo<=x[0]<=hi)))
    return R
def ours():
    R=[]
    for db,runs in (('ks.sqlite','3,4'),('ky.sqlite','3,5')):
        o=mpc.Ours(f'{W/db}:{runs}')
        for P in o.parties():
            t0=P.start; f=lambda t:(t-t0)/1000
            end=P.last
            comp=o.q("select min(t) from event where run_id=? and type='keystone_complete' and guid in (%s)"%','.join(map(str,P.members)),P.run)[0][0]
            end=min(v for v in (comp,P.wipes[2]+15000 if len(P.wipes)>2 else None,t0+2500000,end) if v)
            allts=[];tg=[];dm={}
            for g in P.members:
                v=mpc.our_damage(P,g,t0,end); dm[g]=v
                allts+=[f(x[0]) for x in v]; tg+=[(f(x[0]),x[4]) for x in v]
            bosses=[(f(a),f(b),n) for n,a,b in o.q("select name,opened_ms,ended_ms from encounter where run_id=? and instance_id=? and opened_ms>=? and result!='interrupted'",P.run,P.instance,t0)]
            wp=[f(t) for t in P.wipes]; bosses=[(a,min([b]+[w for w in wp if a<w<b]),n) for a,b,n in bosses]
            tk=[f(x[0]) for x in dm.get(P.tank(),[])]
            secs=[z for z in section(clusters(allts),bosses,tg) if sum(1 for t in tk if z[0]<=t<=z[1])>=5]
            for g,m in P.members.items():
                sp=SP.get(m['spec_id'])
                if not sp: continue
                ev=[(f(t),ft+'.'+ty,p,x,y) for t,ft,ty,p,x,y in o.q("select t,feature,type,payload,x,y from event where run_id=? and guid=? and t between ? and ? and subsystem not in('Items','Guide','Debug','Travel') and not(feature='heal') and not(feature='damage' and type in('taken')) order by t,id",P.run,g,t0,end)]
                cs=[];hold=None
                for t,k,p,x,y in ev:
                    if k=='rotation.cast':
                        d=json.loads(p)
                        if d.get('what')=='face_hold': hold=(t,d['spell'])
                        elif d.get('what')=='face_hold_end' and hold:
                            cs.append((hold[0],max(t,hold[0]+GCD[sp]) if d.get('outcome')=='landed' else t,d['spell'] if d.get('outcome')=='landed' else -d['spell'])); hold=None
                    elif k in('rotation.cast_verified','rotation.cast_unverified'):
                        d=json.loads(p)
                        if d.get('why') in mpc.NOT_CAST or d.get('spell') not in ONGCD: continue
                        st=t-(d.get('read_ms') or 0)/1000
                        cs.append((st,st+max(GCD[sp],CHAN.get(d['spell'],0)),d['spell']))
                cs.sort()
                # a held cast's own row repeats it
                cl=[]
                for c in cs:
                    if any(c[2]==q[2] and c[0]-q[0]<1.0 for q in cl[-3:]) : continue
                    cl.append(c)
                died=[f(t) for t in P.deaths[g]]; rev=[t for t,k,p,x,y in ev if k=='death.revived']
                dead=[(t,next((r for r in rev if r>t),1e9)) for t in died]
                rc=None
                for t,k,p,x,y in ev:
                    if k=='controller.order' and '"kind":"recovery"' in p:
                        d=json.loads(p)
                        if d['state']=='accepted' and rc is None: rc=t
                        elif d['state'] in('landed','cancelled','failed') and rc is not None: dead.append((rc,t)); rc=None
                et=[e[0] for e in ev]
                dead+=[(a+3,b) for a,b in zip([t0*0-1e9]+et,et+[1e9]) if b-a>12]; dead.sort()
                sw=[f(x[0]) for x in dm[g] if x[1]==0 and not x[3]]
                T=[e[0] for e in ev]
                for lo,hi,n in secs:
                    w=minus([(lo,hi)],dead); a=bisect.bisect_left(T,lo-12); b=bisect.bisect_right(T,hi+12)
                    R.append(dict(side='ours',run=f'{db[:2]}{P.run}',party=P.suffix,level=P.level,guid=g,t0=t0,spec=sp,sec=n,lo=lo,hi=hi,dead=sum(max(0,min(hi,q)-max(lo,p)) for p,q in dead),alive=sum(q-p for p,q in w),n=sum(1 for c in cl if lo<=c[0]<hi and c[2]>0),
                        gaps=[x for p,q in w for x in idle([c[:2] for c in cl],p,q,0)],swings=[t for t in sw if lo<=t<=hi],dmg=sum(x[2] for x in dm[g] if lo<=f(x[0])<=hi),ev=[e for e in ev[a:b] if e[1] not in('damage.done','damage.white')] ,dpos=[(e[0],e[3],e[4]) for e in ev[a:b] if e[3] is not None]))
        print(db,len(R),flush=True)
    return R
if __name__=='__main__':
    r=refs(); print(len(r),flush=True); o=ours(); pickle.dump((r,o),open(sys.argv[1],'wb'))
