"""logs.py: every creature's entry into the fight in the stored logs of the dungeon -> logs.json (cached Warcraft Logs pages only, nothing is fetched)"""
import importlib.machinery,importlib.util,sys,pathlib,glob,json,multiprocessing as mp,traceback
sys.dont_write_bytecode=True
from geo import *
T='/home/accoleon/wowmidnight/tools/'
sys.path[:0]=[T+'mplus-compare',T+'mplus-run',T+'lib']
def mc():
    l=importlib.machinery.SourceFileLoader('mc',T+'mplus-compare/mplus-compare');s=importlib.util.spec_from_loader('mc',l);m=importlib.util.module_from_spec(s);sys.modules['mc']=m;l.exec_module(m);return m
CACHE='/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'
ENT={s['entry'] for s in S.values() if s['faction'] in (16,2136,14)}
def one(run):
    try:
        MC=mc(); r=MC.resolve_ref(run,MC.WclCache(pathlib.Path(CACHE))); P=r.players(); own=r.owner(); actors,ab=r.master()
        pos=r.positions(); cov={f'{a}/{b}':v for (a,b),v in r.coverage().items()}
        U=collections.defaultdict(lambda:dict(first=[],deaths=[]))
        npc=lambda i: i in actors and i not in P and i not in own and actors[i].get('gameID') in ENT
        side=lambda i: P.get(i,{}).get('spec') or (P[own[i]]['spec']+' pet' if i in own else None)
        for dt in ('DamageDone','DamageTaken','Casts','Debuffs','Buffs','Interrupts','Deaths','Healing'):
            for h in ('Friendlies','Enemies'):
                for e in r.events(dt,h,check=False):
                    t=round(r.fs(e['timestamp']),3); s,d=e.get('sourceID'),e.get('targetID'); a=e.get('abilityGameID')
                    if npc(s): U[f"{s}.{e.get('sourceInstance',0)}"]['first'].append((t,'own',e['type'],a,side(d)))
                    if npc(d) and (side(s) or e['type']=='death'):
                        if e['type']=='death': U[f"{d}.{e.get('targetInstance',0)}"]['deaths'].append(t)
                        else: U[f"{d}.{e.get('targetInstance',0)}"]['first'].append((t,'on',e['type'],a,side(s)))
        out=[]
        for k,v in U.items():
            if not v['first']: continue
            # an aura of its own is no fight (Gathering 1241217 and 1241219 stand from the start), nor a cast at no member with nothing of a fight within 5 s
            F=sorted({f for f in v['first'] if not (f[1]=='own' and ('buff' in f[2] or f[2] in ('heal','absorbed')) and not f[4])},key=lambda x:x[0])
            sure=[f[0] for f in F if f[1]=='on' or f[4]]
            F=[f for f in F if f[1]=='on' or f[4] or any(0<=t-f[0]<=5 for t in sure)]
            if not F or not sure: continue
            i=int(k.split('.')[0]); p=[(q[0],round(q[2],1),round(-q[1],1)) for q in pos.get(k,[])]
            out.append(dict(key=k,entry=actors[i]['gameID'],first=F[0][0],events=F[:6],own=next((f for f in F if f[1]=='own'),None),on=next((f for f in F if f[1]=='on' ),None),last=F[-1][0],death=v['deaths'][:1],pos=p[:12]))
        mem={str(m):[[q[0],round(q[2],1),round(-q[1],1)] for q in pos.get(f'{m}.0',[])] for m in P}
        dur=(r.end_ms-r.start_ms)/1000 if r.end_ms else None
        return dict(run=run,dur=dur,npos=sum(len(v) for v in pos.values()),level=r.record.get('mythic_level'),cov=cov,units=out,members=mem,specs={str(m):P[m]['spec'] for m in P})
    except BaseException as e:
        return dict(run=run,error=f'{type(e).__name__}: {e}')
if __name__=='__main__':
    more=[r for r,k,_ in json.load(open(W+'/more.json')) if 'DamageDone' in k]
    runs=more+sorted(os.path.basename(f)[:-5] for f in glob.glob('/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/*.json'))
    with mp.Pool(8) as p: L=p.map(one,runs,chunksize=1)
    json.dump(L,open(W+'/logs.json','w'))
    for l in L:
      if '#' in l['run']: print(l['run'],l.get('level'),l.get('dur'),l.get('npos'),l.get('cov',{}).get('DamageDone/Friendlies'),l.get('error') or f"{len(l['units'])} creatures",{k:len(v) for k,v in l.get('cov',{}).items()} if 'cov' in l else '')
