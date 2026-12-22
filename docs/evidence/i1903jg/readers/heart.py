"""heart.py DB:RUN SUFFIX[,..] [FROM]: from the Sentinel of Winter's kill (or the staged start, FROM key seconds) to Nalorakk's pull: every route creature's first and last contact and death,
fight and gap spans with the classes of the gap, deaths with the last 5 s of hits, wipes, holds. Seconds count from the start of the stretch."""
import sqlite3,json,sys,collections as C,os
W=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); db,r=sys.argv[1].split(':'); r=int(r)
c=sqlite3.connect(f'file:{W}/{db}.sqlite?mode=ro',uri=True); N=dict(c.execute('select guid,name from bot'))
# a later wave's bots reuse guids: names.RUN.json holds this run's
if os.path.exists(f'{W}/names.{r}.json'): N={int(k):v for k,v in json.load(open(f'{W}/names.{r}.json')).items()}
PK={11000468:23,11000452:23,11000493:23,11000483:24,11000645:25,11000643:25,11000644:25,11000642:25,11000460:26,12197000:26,12197001:26,12197002:26,12197003:26,11000470:27,12197004:27,12197005:27,12197006:27,12197007:27,11000481:28,11000482:28,11000486:28,12190001:29}
NM={245139:'Mystic',245143:'Totemcaller',245145:'Beasttamer',245190:'Saberfang',245146:'Warbringer',244889:'Nanea',246404:'Nalorakk',272074:'VolatileTotem'}
TRASH=set(NM)-{246404}
def party(s,frm=None):
    M={g:x[:4] for g,x in N.items() if x[-len(s):]==s and len(x)>len(s)+4}; q=','.join(map(str,M))
    ks=[(t,json.loads(p)) for t,p in c.execute(f"select t,payload from event where run_id=? and guid in ({q}) and feature='run' and type='keystone' order by t",(r,))]
    t0,k=next((t,d) for t,d in ks if d['result']=='running'); lv=k['level']
    if frm is None:
        e=c.execute("select ended_ms from encounter where run_id=? and instance_id=? and name='Sentinel of Winter' and result='kill'",(r,k['instance_id'])).fetchone()
        st=c.execute(f"select max(t) from event where run_id=? and guid in ({q}) and feature='stage' and type='afterboss'",(r,)).fetchone()[0]
        if not e and not st: return None
        T=st or e[0]
    else: T=t0+frm*1000
    na=c.execute("select opened_ms from encounter where run_id=? and instance_id=? and name='Nalorakk' and opened_ms>? order by opened_ms",(r,k['instance_id'],T)).fetchone()
    # a pull that still runs has no encounter row yet: his first contact
    if not na: na=c.execute(f"select min(t) from event where run_id=? and guid in ({q}) and t>? and feature='damage' and (payload like '%\"target_entry\":246404,%' or payload like '%\"source_entry\":246404,%')",(r,T)).fetchone(); na=na if na and na[0] else None
    end=c.execute(f"select max(t) from event where run_id=? and guid in ({q})",(r,)).fetchone()[0]
    return dict(s=s,lv=lv,M=M,q=q,T=T,t0=t0,inst=k['instance_id'],na=na and na[0],end=na[0] if na else end)
def rows(P,fs): return [((t-P['T'])/1000,P['M'][g],f,ty,json.loads(p),x,y) for t,g,f,ty,p,x,y in c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and guid in ({P['q']}) and t between ? and ? and feature in ({','.join(repr(f) for f in fs)}) order by t,id",(r,P['T'],P['end']+1000))]
def main(P):
    R=rows(P,['damage','pull','death','wipe','recovery','lead','run','step','boon','gate','consumable','controller'])
    ct={}; sp={}; hits=C.defaultdict(list)
    for t,m,f,ty,d,x,y in R:
        if f=='pull' and ty=='engaged' and d.get('guid'): sp[d['guid']]=d.get('spawn_id')
        if f!='damage': continue
        if ty in('done','white','pet_white'): u,e,a,k=d.get('target_guid') or '',d.get('target_entry'),d.get('amount',0),d.get('killed')
        elif ty=='taken':
            u,e,a,k=d.get('source_guid') or '',d.get('source_entry'),0,False; hits[m].append((t,d))
        else: continue
        if e not in NM or e==272074: continue
        z=ct.setdefault(u,[t,t,None,e,0]); z[1]=t; z[4]+=a
        if k: z[2]=t
    L=sorted((z[0],z[1],z[2],z[3],u,z[4]) for u,z in ct.items())
    n=(P['end']-P['T'])/1000
    print(f"\n=== {P['s']} +{P['lv']} start at key second {(P['T']-P['t0'])/1000:.0f}; Nalorakk pulled {('+%.0f s'%n) if P['na'] else 'no; read to +%.0f s'%n}")
    g=C.OrderedDict()
    for a,b,dd,e,u,h in L: g.setdefault((PK.get(sp.get(u)),NM[e]),[]).append(f"{a:.0f}-{b:.0f}{'' if dd else ' alive'}")
    pk=C.OrderedDict()
    for (p,nm),v in g.items(): pk.setdefault(p,[]).append(nm+' '+', '.join(v))
    for p,v in sorted(pk.items(),key=lambda x:x[0] or 99): print('  pack',p,'|',' | '.join(v))
    iv=[]
    for a,b in sorted((a,b) for a,b,dd,e,u,h in L if e!=246404):
        if iv and a<=iv[-1][1]+3: iv[-1][1]=max(iv[-1][1],b)
        else: iv.append([a,b])
    print('  fights',[f'{a:.0f}-{b:.0f}' for a,b in iv],'fight s',round(sum(b-a for a,b in iv)))
    for t,m,f,ty,d,x,y in R:
        if f=='death' and ty=='died':
            h=C.Counter(); mx=1
            for u,v in hits[m]:
                if t-6<=u<=t+.3: h[(NM.get(v.get('source_entry'),v.get('source_entry')),v.get('spell'))]+=v['health_removed']+v.get('overkill',0); mx=v['max_hp']
            print(f"  death {t:.0f} {m} ({x:.0f},{y:.0f}) killer {NM.get(d.get('killer_entry'),d.get('killer_entry'))} last 6 s: "+', '.join(f'{a} {b} {100*v/mx:.0f}%' for (a,b),v in h.most_common(5)))
        elif f=='wipe': print(f'  wipe {t:.0f} {ty} {str(d)[:140]}') if d.get('result') in('detected',) else None
    H=C.Counter()
    for t,m,f,ty,d,x,y in R:
        if (f,ty) in(('pull','healer_hold'),('lead','regroup'),('pull','prepull'),('recovery','start'),('recovery','resume'),('pull','patrol_wait'),('pull','cleared'),('pull','route_pull'),('step','open'),('pull','capacity')) :
            if '-v' in sys.argv: print(f"    {t:.0f} {f}.{ty} "+' '.join(f'{a}={b}' for a,b in d.items() if a not in('group','instance_id'))[:260])
if __name__=='__main__':
    for s in sys.argv[2].split(','):
        P=party(s,float(sys.argv[3]) if len(sys.argv)>3 and sys.argv[3]!='-v' else None)
        print('\n===',s,'did not kill the Sentinel') if not P else main(P)
