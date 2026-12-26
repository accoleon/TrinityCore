from lib import *
import pickle
DEF={'Die by the Sword','Defensive Stance','Ignore Pain','Spell Reflection','Rallying Cry','Impending Victory','Bitter Immunity','Berserker Rage','Berserker Shout','Silvermoon Health Potion','Healthstone','Demonic Healthstone','Victory Rush'}
MOVE={'Heroic Leap','Charge','Intervene','Avatar','Bladestorm','Ravager','Colossus Smash','Warbreaker','Champion\'s Spear','Demolish'}
out={}
for L in LOGS:
    r=mc.resolve_ref(L,cache); pl=r.players(); act,ab=r.master()
    nm=lambda a:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(a)) or str(a)
    w=[g for g,p in pl.items() if 'Arms' in p['spec']][0]; tk=[g for g,p in pl.items() if p['role']=='tank'][0]; h=[g for g,p in pl.items() if p['role']=='healer'][0]
    P=r.positions(); pw,pt,ph=P[f'{w}.0'],P[f'{tk}.0'],P[f'{h}.0']
    foes={k:v for k,v in P.items() if int(k.split('.')[0]) not in pl and (act.get(int(k.split('.')[0])) or {}).get('type')=='NPC' and v and max(x[5] for x in v)>3e6}
    def at(p,t,tol=2.5):
        i=bisect.bisect_left(p,[t]); c=[x for x in p[max(0,i-1):i+1] if abs(x[0]-t)<=tol]
        return min(c,key=lambda x:abs(x[0]-t)) if c else None
    def after(p,t,lim):
        i=bisect.bisect_left(p,[t]); return p[i] if i<len(p) and p[i][0]<=t+lim else None
    dd=lambda a,b:math.hypot(a[1]-b[1],a[2]-b[2]) if a and b else None
    end=max(x[0] for x in pw)
    casts=[(r.fs(e['timestamp']),nm(e['abilityGameID']),e.get('targetID'),e['abilityGameID']) for e in r.events('Casts','Friendlies',check=False) if e.get('sourceID')==w and e.get('type')=='cast']
    cnt=C.Counter(n for _,n,_,_ in casts)
    print('=====',L,'+%s'%json.load(open(W+'docs/reference/mplus/den-of-nalorakk/'+L+'.json'))['mythic_level'],pl[tk]['spec'],'end %.0f'%end,{n:cnt[n] for n in sorted(DEF|MOVE) if cnt[n]})
    rows=[]
    for t,n,tg,_ in casts:
        if n not in('Heroic Leap','Charge','Intervene'): continue
        a=at(pw,t,1.5); b=after(pw,t+(.9 if n=='Heroic Leap' else .5),2.5)
        if not a or not b: continue
        tt=at(pt,b[0]); hh=at(ph,b[0]); ta=at(pt,t)
        f0=sorted(x for x in(dd(a,at(v,t,1.5)) for v in foes.values()) if x is not None); f1=sorted(x for x in(dd(b,at(v,b[0],1.5)) for v in foes.values()) if x is not None)
        # seconds the tank has been within 12 yd of the landing
        i=bisect.bisect_left(pt,[b[0]])-1; since=None; last=b[0]
        while i>=0 and dd(pt[i],b)<=12: since=b[0]-pt[i][0]; i-=1
        tm=min((x[0] for x in pt if x[0]>t-1 and x[0]<t+25 and dd(x,b)<=12),default=None)
        rows.append(dict(t=round(t),n=n,len=dd(a,b),tank0=dd(a,ta),tank=dd(b,tt),heal=dd(b,hh),near0=f0[0] if f0 else None,near=f1[0] if f1 else None,n8=sum(x<=8 for x in f1),n8b=sum(x<=8 for x in f0),since=since,ahead=(tm-b[0]) if since is None and tm else None,hp0=round(100*a[4]/max(1,a[5])),hp5=min([round(100*x[4]/max(1,x[5])) for x in pw if b[0]<=x[0]<=b[0]+5] or [100])))
    out[L]=rows
    for n in('Heroic Leap','Charge','Intervene'):
        R=[x for x in rows if x['n']==n]
        if not R: continue
        g=lambda k:[x[k] for x in R if x[k] is not None]
        print(f"{n}: n {len(R)} per 10 min {len(R)*600/end:.1f} | length med {med(g('len'))} | tank at landing med {med(g('tank'))} p90 {q(g('tank'),.9)} max {q(g('tank'),1)} over20 {sum(x>20 for x in g('tank'))} | healer med {med(g('heal'))} p90 {q(g('heal'),.9)} over40 {sum(x>40 for x in g('heal'))} | tank first within 12 yd {len(g('since'))}, before it {len(g('ahead'))} never {len(R)-len(g('since'))-len(g('ahead'))}; since med {med(g('since'))} | foes in 8 before {med(g('n8b'))} after {med(g('n8'))} | hp5 min {min(g('hp5'))}")
    print('  leaps',[(x['t'],'len %.0f tank0 %.0f tank %.0f heal %s n8 %d>%d hp %d>%d'%(x['len'],x['tank0'] or -1,x['tank'] or -1,x['heal'] and round(x['heal']),x['n8b'],x['n8'],x['hp0'],x['hp5'])) for x in rows if x['n']=='Heroic Leap'])
pickle.dump(out,open('logmoves.pkl','wb'))
