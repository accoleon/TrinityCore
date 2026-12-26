"""logrogue.py OUT: every cast of the Subtlety Rogue of the stored logs at +20 and above, 15 s before to 25 s after each large stand and each boss's first blow."""
from sh import *
import math, pickle, bisect
RUNS='22537757 22980036 23320902 23351536 24460440 24953478 26968381 26976463 27177711 27217303 27263458 27596246 27648502 27681167 27700909'.split()
BOSS={241812:'The Hoardmonger',244100:'Sentinel of Winter',244889:'Loa Speaker Nanea',246404:'Nalorakk'}
RIDGE=(4517,-5302)
BUFF={121471:'Blades',185313:'Dance',185422:'Dance',1784:'Stealth',11327:'Vanish',115191:'Stealth',115192:'Subterfuge',1269163:'AncientReady',462128:'CoupReady',212283:'Symbols',315496:'SnD',114018:'Shroud',2983:'Sprint'}
def near(v,t,tol=3):
    k=[x[0] for x in v];i=bisect.bisect(k,t);c=[v[j] for j in(i-1,i) if 0<=j<len(v)]
    b=min(c,key=lambda x:abs(x[0]-t),default=None);return b if b and abs(b[0]-t)<=tol else None
def load(run):
    f=f'{T}/ref/rogue-{run}.pkl'
    if os.path.exists(f): return pickle.load(open(f,'rb'))
    r=ref(run);A,names=r.master();pl=r.players();ow=r.owner()
    g=next(a for a,p in pl.items() if p['spec']=='Rogue-Subtlety');tk=next(a for a,p in pl.items() if p['role']=='tank')
    ent=lambda a:A.get(a,{}).get('gameID')
    S=dict(run=run,level=getattr(r,'record',{}) and r.record.get('level') or r.record.get('mythic_level'),names=names,casts=[],dmg=[],buff=[],g=g,tank=tk)
    for e in r.events('Casts','Friendlies',-5,2100,check=False):
        if e.get('sourceID')==g and e['type']in('cast','begincast'):
            cr={c['type']:(c['amount'],c.get('cost',0),c['max']) for c in e.get('classResources',[])}
            S['casts'].append((r.fs(e['timestamp']),e['abilityGameID'],cr.get(4),cr.get(3),e.get('targetID'),bool(e.get('fake')),e['type']))
    for e in r.events('DamageDone','Friendlies',-5,2100,check=False):
        s=e.get('sourceID')
        if e['type']=='damage' and ow.get(s,s) in pl: S['dmg'].append((r.fs(e['timestamp']),ow.get(s,s),f"{e.get('targetID')}.{e.get('targetInstance',0) or 0}",ent(e.get('targetID')),e['abilityGameID'],(e.get('amount')or 0)+(e.get('absorbed')or 0)))
    for h in('Friendlies',):
        for e in r.events('Buffs',h,-5,2100,check=False):
            if e.get('targetID')==g and e['type'] in('applybuff','removebuff','refreshbuff','applybuffstack','removebuffstack'): S['buff'].append((r.fs(e['timestamp']),e['type'],e['abilityGameID'],e.get('stack')))
    P=r.positions();S['pos']={a:[(x[0],x[2],-x[1]) for x in (P.get(f'{a}.0') or P.get(f'{a}.1') or [])] for a in pl}
    S['spec']={a:p['spec'] for a,p in pl.items()}
    S['gathers']=[(w,) for w in mc.ref_gathers(r,6)]
    pickle.dump(S,open(f,'wb'));return S
def anchors(S):
    out=[]
    first={}
    for t,g,u,e,sp,am in S['dmg']:
        if e in BOSS and am>0: first.setdefault(e,t)
    for e,t in first.items(): out.append((t,BOSS[e]))
    # ridge: the tank reaches the ridge's stand
    v=S['pos'][S['tank']];rt=next((x[0] for x in v if math.dist(x[1:],RIDGE)<9 and x[0]>200),None)
    if rt: out.append((rt,'Ridge'))
    for (w,) in S['gathers']:
        st=w.get('stand') if isinstance(w,dict) else getattr(w,'stand',None)
        if st and not any(abs(st-t)<8 for t,_ in out): out.append((st,'gather'))
    return sorted(out)
def rows(S,t0,lo=-15,hi=25):
    nm=lambda i:S['names'].get(i) or SPELLS.name(i);dt=[d for d in S['dmg'] if d[1]==S['g'] and t0+lo-2<=d[0]<=t0+hi+2]
    out=[]
    for c in S['casts']:
        t=c[0]-t0
        if not lo<=t<=hi or c[5]: continue
        a=near(S['pos'][S['g']],c[0]);b=near(S['pos'][S['tank']],c[0])
        hit={d[2] for d in dt if 0<=d[0]-c[0]<.8 and d[5]>0 and (d[4]==c[1] or nm(d[4])==nm(c[1]))};al={d[2] for d in dt if -1<d[0]-c[0]<1}
        held={}
        for x in S['buff']:
            if x[0]>c[0]+.01: break
            held[x[2]]=x[1]!='removebuff'
            if x[2]==196911: held['st']=0 if x[1]=='removebuff' else (x[3] or 1)
        out.append((t,nm(c[1])+('(begin)' if c[6]!='cast' else ''),c[2],c[3],round(math.dist(a[1:],b[1:])) if a and b else None,len(hit),len(al),['st%s'%held.get('st','?')]+sorted({BUFF[k] for k,v in held.items() if v and k in BUFF}),c[1]))
    return out
if __name__=='__main__':
    out=open(sys.argv[1],'w')
    for run in RUNS:
        S=load(run)
        for t0,n in anchors(S):
            R=rows(S,t0);D=lambda a,b,g=S['g']:sum(d[5] for d in S['dmg'] if d[1]==g and a<=d[0]-t0<b)/1e6
            print(f"\n## {run} {n} at fight second {t0:.1f}; Rogue M -5-0 {D(-5,0):.1f} 0-5 {D(0,5):.1f} 0-10 {D(0,10):.1f} 0-20 {D(0,20):.1f} | party 0-20 {sum(d[5] for d in S['dmg'] if 0<=d[0]-t0<20)/1e6:.0f}; buffs known {any(abs(b[0]-t0)<20 for b in S['buff'])}",file=out)
            for r in R: print(f"{r[0]:6.1f} {r[1]:22} cp {r[2][0] if r[2] else '-':>2}{'-%d'%r[2][1] if r[2] and r[2][1] else '':3} en {r[3][0] if r[3] else '-':>3}{'-%d'%r[3][1] if r[3] and r[3][1] else '':4} tank {r[4]} hit {r[5]} any {r[6]} {' '.join(r[7])}",file=out)
