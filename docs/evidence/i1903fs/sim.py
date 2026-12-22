"""sim.py: recorded gathers replayed with the healer's own casts replaced by the rows of a rotation file.
The members' losses and the healing they got from anyone but the healer are the recorded ones (losses times a factor); the healer's spells have
the amounts measured in amounts.txt. The rows are read from the .dsl itself (includes expanded), so before and after are the two files.
What it does not know: line of sight, mana, the enemies' answer to a changed fight."""
import re,random,collections,bisect,pickle,sys,os
RD='/home/accoleon/wowmidnight/stacks/active/i1903fs/tree/contrib/bots/rotations/'
KNOWS={61295,1064,8004,73685,5394,444995,108287,98008,108280,378081,974,77130,57994,470411,51505,188443,188196,79206,108271,207401,383013}
CD={61295:(5.5,2),73685:(20,1),5394:(25,2),444995:(25,1),108287:(10,1),108280:(120,1),98008:(180,1),378081:(60,1),51505:(8,2),470411:(6,1),108271:(120,1),79206:(120,1),77130:(8,1),188443:(0,1),188196:(0,1),1064:(0,1),8004:(0,1),57994:(12,1),383013:(120,1)}
def expand(p,args=()):
    out=[]
    for l in open(p):
        l=l.rstrip('\n')
        for k,a in enumerate(args,1): l=l.replace(f'${k}',a)
        if l.startswith('include '): q=l.split(); out+=expand(RD+q[1],q[2:])
        elif l.startswith('when'): out.append(l)
    return out
SELF={'self_hp_pct':'S.hpp(S.h)','projected_hp_pct':'S.proj(S.h)','in_combat':'True','group_members':'5','self_level':'90','self_mana_pct':'80','is_moving':'S.moving','mana_budget_pct':'200','pull_gather':'S.gather','stand_ms':'S.stand','victim':'True','group_tank':'S.up(S.t)','target_hp_pct':'S.proj(T)','target_projected_hp_pct':'S.proj(T)','group_cooldown_claimed':'S.claimed()','deadly_count':'S.deadly()','group_cooldown_members':'3','assigned_group_cooldown_spell':'0','assigned_dispel_spell':'S.dsp()','dispel_magic_curse':'False','lust_caster':'False','self_deadly':'S.deadlyone(S.h)','defensive_held':'False','lead_absorb':'2500','tank':'"t"','healer':'"h"','leaving':'False','retreating':'False','boss_fight':'False','encounter_in_progress':'False','raid_cooldown_window':'False','raid_damage_ms':'-1','interruptible_caster':'False','resting':'False','eating':'False','drinking':'False','keystone_start_ms':'0','is_in_instance':'True','keystone_running':'True','ready_for_combat':'True','movement_is_mounted':'False','victim_max_hp':'2e7','role':'"h"','potion_waits_for_lust':'False','heal_wanted_ms':'0'}
FN={'knows':'S.knows','ready':'S.ready','ready_ms':'S.readyms','has_aura':'S.aura','own_aura_up':'S.oaura','weapon_imbued':'True or S.aura','poison_class_up':'False and S.aura','heal_not_needed':'False and S.aura','dot_still_running':'S.dot','target_aura':'S.taura(T)','party_hit_ms':'S.partyhit','party_incoming_pct':'S.incoming','target_enemies_within':'S.enem','enemies_within':'S.enem','own_summon_distance':'S.totdist','own_summon_allies':'0*S.one','ally_cluster_count':'0*S.one','boss_reserve':'False and S.aura','carries':'0*S.one','pack_stacked':'S.enem','projected_loss_pct':'S.lossp(S.h,'}
EL={'hp_pct':'S.hpp(e)','projected_hp_pct':'S.proj(e)','alive':'S.up(e)','distance':'S.dist(e)','role':'S.role[e]','is_self':'(e==S.h)','tank':'"t"','healer':'"h"','lead_absorb':'2500'}
EF={'has_aura':'S.maura(e,','has_my_aura':'S.maura(e,','projected_loss_pct':'S.lossp(e,','dispellable_dot':'False and S.one('}
def close(s,i):
    d=0
    for j in range(i,len(s)):
        d+=(s[j]=='(')-(s[j]==')')
        if d==0: return j
def names(s,V,F):
    def r(m):
        w=m.group(1)
        if m.group(2): 
            if w in F: f=F[w]; return f+'(' if '(' not in f or f.endswith(')') else f
            return w+'(' if w in('and','or','not') else 'S.unk('
        if w in('and','or','not','True','False'): return w
        return V.get(w,'S.unkv("'+w+'")')
    return re.sub(r'(?<![\w"])([a-z_]+)(\()?',r,s)
def tr(s):
    out='';i=0
    pat=re.compile(r'\b(count|any|first|lowest_hp)\(party_members\b')
    while True:
        m=pat.search(s,i)
        if not m: out+=names(s[i:],SELF,FN); break
        out+=names(s[i:m.start()],SELF,FN); j=close(s,s.index('(',m.start())); body=s[m.end():j].lstrip(' ,') or 'alive'
        out+=f'S.{m.group(1)}(lambda e: '+names(body,EL,EF)+')'; i=j+1
    return re.sub(r'(?<![<>!=])=(?!=)','==',out) if False else out
class Rows:
    def __init__(s,p):
        s.r=[]
        for l in expand(p):
            g,a=l[5:].rsplit('->',1); a=a.strip().split(None,2)
            if a[0] not in('cast','cast_at') or not a[1].isdigit(): continue
            sp=int(a[1]); t=a[2] if len(a)>2 else 'victim'
            if t.startswith('at '): t='self'
            kind='P' if t=='party_member' else 'E'
            te=None
            if t in('self',): te='S.h'
            elif t=='group_tank': te='S.t'
            elif t=='assigned_dispel_target': te='S.t'
            elif t.startswith(('first(','lowest_hp(')): te=tr(t)
            elif t in('victim','attacker'): te='S.t'
            elif kind=='P': te='T'
            else: te='S.h'
            src=tr(g).replace('group_tank','S.t')
            if sp not in KNOWS: continue
            try: s.r.append((sp,kind,compile(src.strip(),l[:80],'eval'),compile(te.strip(),l[:80],'eval'),l))
            except SyntaxError as x: raise SystemExit(f'{l}\n{src}\n{x}')
def seen(rows,W=20):
    """HealingSeen of BotGatherProjection.h: rows (healing from one another, need, mean health %) a second -> (peak, limit)"""
    pk=0;lim=-1
    for i in range(W,len(rows)+1):
        w=rows[i-W:i]; h=sum(x[0] for x in w)/W; pk=max(pk,h)
        if h<.9*sum(x[1] for x in w)/W and sum(x[2] for x in w)/W<80: lim=max(lim,h)
    return pk,lim
class Sim:
    """one gather"""
    def __init__(S,g,rows,factor=1.0,seed=0,pick='role',busyp=.10,fixes=True,opt=None):
        S.g=g; S.R=rows.r; S.rng=random.Random(seed); S.role=g['role']; S.h=g['h']; S.t=next(m for m in S.role if S.role[m]=='t'); S.pick=pick; S.F=fixes; S.opt=opt or {}
        S.max=dict(g['max']); S.hp={m:S.max[m] for m in S.role}; S.f=factor; S.loss=g['loss']; S.other=g['other']; S.ct={m:[x[0] for x in S.loss[m]] for m in S.role}
        S.cum={}
        for m in S.role:
            c=[0]
            for x in S.loss[m]: c.append(c[-1]+x[1]*factor)
            S.cum[m]=c
        S.cdr={}; S.auras={}; S.ma=collections.defaultdict(dict); S.now=0; S.moving=False; S.gather=1; S.stand=0; S.dead={}; S.eff=S.raw=0; S.need=0; S.cnt=collections.Counter(); S.ceff=collections.Counter(); S.craw=collections.Counter(); S.bys=[[0,0] for _ in range(int(g['n'])+2)]; S.totem=[]; S.rain=0; S.claim=-99; S.minhp=collections.Counter()
        S.hs=[[0,0,0,0] for _ in range(int(g['n'])+3)]; S.extra=[]; S.low=collections.Counter(); S.lowh=collections.Counter()
    # gates
    def one(S,*a): return 1
    def unk(S,*a): return 0
    def unkv(S,w): return 0
    def up(S,m): return m not in S.dead
    def hpp(S,m): return 100*S.hp[m]/S.max[m]
    def between(S,m,a,b):
        c=S.cum[m]; t=S.ct[m]; return c[bisect.bisect_right(t,b)]-c[bisect.bisect_right(t,a)]
    def lossp(S,m,ms):
        L=ms/1000; k=(m,ms,S.now); 
        if S._lk.get(k) is None: S._lk[k]=1.3*(.5*S.between(m,S.now,S.now+L)+.5*S.between(m,S.now-3,S.now)*L/3)*100/S.max[m]
        return S._lk[k]
    def proj(S,m):
        if m is None: return 0
        return max(0,min(100,S.hpp(m)-S.lossp(m,2500)+S.hr(m)*2.5))
    def hr(S,m):
        v=S.ma[m].get('h',()); return sum(a for t,a in v if S.now-t<4)/4*100/S.max[m]*.8
    def knows(S,s): return s in KNOWS
    def ready(S,s):
        if s==5394 and 1267089 in S.auras: return True
        c,n=CD.get(s,(1,1)); u=[x for x in S.cdr.get(s,()) if x>S.now]; return len(u)<n
    def readyms(S,s): return int(1000*(S.now-max([0]+S.cdr.get(s,[])))) if S.ready(s) else 0
    def aura(S,s): return S.auras.get(s,0)>S.now
    def oaura(S,s): return S.auras.get(s,0)>S.now
    def dot(S,s): return S.auras.get(s,0)>S.now
    def taura(S,T): return lambda s,left=0: S.maura(T,s) if T else (s==974)
    def maura(S,m,s,left=0): return s in(974,462854) or S.ma[m].get(s,0)>S.now+left/1000
    def dist(S,m): return 10
    def claimed(S): return S.now-S.claim<6
    def deadlyone(S,m): return S.up(m) and S.proj(m)<=10
    def deadly(S): return sum(S.deadlyone(m) for m in S.role)
    def dsp(S): return 77130 if S.dq and S.dq[0]<=S.now else 0
    def partyhit(S,p):
        for t,sz in S.g['phit']:
            if t>S.now and t<S.now+10 and sz*S.f>=p: return int((t-S.now)*1000)
        return -1
    def incoming(S,ms): return sum(S.lossp(m,ms) for m in S.role if S.up(m))
    def enem(S,*a): s=int(S.now); return S.g['alive'][s] if s<len(S.g['alive']) else 0
    def totdist(S,*a): return S.g['walk'] if S.gather==0 else 0
    def count(S,f): return sum(bool(f(m)) for m in S.role if S.up(m))
    def any(S,f): return any(f(m) for m in S.role if S.up(m))
    def first(S,f): return next((m for m in S.role if S.up(m) and f(m)),None)
    def lowest_hp(S,f):
        v=[m for m in S.role if S.up(m) and f(m)]; return min(v,key=S.hpp) if v else None
    def party(S,band):
        b=None;bs=-1
        for m in S.role:
            if not S.up(m): continue
            p=S.proj(m)
            if p>=band: continue
            if S.pick=='role': sc={'t':100,'h':80,'d':50}[S.role[m]]+100-p
            else: sc=S.score(m,p)
            if sc>bs: b,bs=m,sc
        return b
    def score(S,m,p): return {'t':10,'h':8,'d':0}[S.role[m]]*(p>40)+100-p
    # healing
    def heal(S,m,amt,sp,crit=True):
        if m in S.dead: return
        amt*=S.opt.get('amp',1.)
        c=crit and S.rng.random()<.42
        if c: amt*=2.17
        e=min(amt,S.max[m]-S.hp[m]); S.hp[m]+=e; S.eff+=e; S.hs[int(S.now)][1 if m==S.h else 2]+=e; S.raw+=amt; S.ceff[sp]+=e; S.craw[sp]+=amt; s=int(S.now); 
        if s<len(S.bys): S.bys[s][0]+=e; S.bys[s][1]+=amt
        S.rune=getattr(S,'rune',-9)
        if sp in(77472,61295,73685,1064) and S.now-S.rune>7: S.rune=S.now; r=16e3 if S.F else 48e3; x=min(r,S.max[m]-S.hp[m]); S.hp[m]+=x; S.eff+=x; S.raw+=r; S.ceff[1263002]+=x; S.craw[1263002]+=r
        v=S.ma[m].setdefault('h',[]); v.append((S.now,amt)); 
        if len(v)>40: del v[:20]
        if sp in(77472,61295,1064,73685) : S.extra.append([S.now+1.5,S.now+7.5,m])   # Earthliving on some
        return c
    def mast(S,m): return 1-S.hp[m]/S.max[m]
    def aa(S,crit):
        if crit and S.rng.random()<.6:
            v=[m for m in S.role if S.up(m) and S.hp[m]<S.max[m]]
            if v: S.heal(min(v,key=S.hpp),105e3,382311,False)
    def spend(S):
        k=1.
        if S.aura(73685): k=1.25; S.opt.get('ulall') or S.auras.pop(73685)
        return k
    def cast(S,sp,T):
        """returns the time it takes; effects at its end are queued"""
        g=1.22*S.opt.get('gcd',1.); S.cnt[sp]+=1; c,n=CD.get(sp,(0,1))
        if c and not(sp==5394 and 1267089 in S.auras): S.cdr.setdefault(sp,[]); S.cdr[sp]=[x for x in S.cdr[sp] if x>S.now]; S.cdr[sp].append((max(S.cdr[sp]) if S.cdr[sp] and n>1 else S.now)+c)
        if sp in(1064,8004,188443,188196,51505):
            ct={1064:1.66,8004:1.66,188443:1.67,188196:1.55,51505:1.6}[sp]
            if S.aura(378081): ct=0; S.auras.pop(378081); S.auras[1267089]=S.now+60; S.cdr[378081]=[S.now+60]
            elif sp in(1064,8004):
                if S.auras.get('tw',0)>0: ct*=.8; S.auras['tw']-=1
                if S.aura(73685): ct*=.7
            S.pend=(S.now+ct,sp,T); return max(g,ct)
        if sp==61295:
            S.auras['tw']=2; x=S.heal(T,(57+62*S.mast(T))*1e3*S.spend(),61295); S.aa(x); S.ma[T][61295]=S.now+18; S.hots[T]=S.now+18; S.ma[T][207400]=S.now+10
            if S.rng.random()<.06: S.auras[1267089]=S.now+30
            S.ptc+=1
            if S.ptc>=5:
                S.ptc=0; o=[m for m in S.role if S.up(m) and m!=T]
                if o: m=min(o,key=S.hpp); S.heal(m,(57+62*S.mast(m))*1e3,61295); S.hots[m]=S.now+18
        elif sp==73685: S.aa(S.heal(T,(112+60*S.mast(T))*1e3,73685)); S.auras[73685]=S.now+10
        elif sp==5394:
            S.lively(); g=1.
            if 1267089 in S.auras:
                S.auras.pop(1267089)
                for m in sorted((m for m in S.role if S.up(m)),key=S.hpp)[:3]: S.heal(m,(85+40*S.mast(m))*1e3,1268684)
                S.totem.append([S.now+.5,S.now+18,3,16e3,1267745,1.3])
            else: S.totem.append([S.now+.5,S.now+20,2,13.5e3,52042,1.3])
        elif sp==444995:
            S.rain=S.now+24; S.nr=S.now+.5; g=1.
            for m,x in S.hots.items():
                if x>S.now and S.up(m): S.heal(m,38e3*(1+.4*S.mast(m)),462425,S.F)
        elif sp==108280:
            S.claim=S.now; S.lively()
            if S.F: S.tide=[S.now,S.now+10]
        elif sp==98008:
            S.claim=S.now; S.link=S.now+6; S.lively()
        elif sp==378081: S.auras[378081]=S.now+300; S.cdr[378081]=[S.now+1e4]; return 0.
        elif sp in(108271,79206,57994): S.auras[sp]=S.now+12; return 0.
        elif sp==77130 and S.dq: S.dq.pop(0)
        elif sp==470411: S.auras[188389]=S.now+18
        elif sp in(108287,): pass
        return g
    def chain(S,T,k,sp=1064):
        v=[m for m in S.role if S.up(m) and m!=T]; v.sort(key=S.hpp); L=([T] if S.up(T) else [])+v[:4]
        for i,m in enumerate(L):
            S.heal(m,(56+45*S.mast(m))*(1,.95,.9,.85,.8)[i]*1e3*k,sp); S.ma[m][207400]=S.now+10
    def lively(S):
        u=[m for m in S.role if S.up(m)]
        if u: S.chain(min(u,key=S.hpp),1.,458221)
    def land(S):
        t,sp,T=S.pend; S.pend=None
        if sp==1064:
            S.chain(T,S.spend())
        elif sp==8004 and S.up(T): S.aa(S.heal(T,(155+110*S.mast(T))*1e3*S.spend(),77472)); S.ma[T][207400]=S.now+10
    def run(S,until=None):
        g=S.g; S._lk={}; S.pend=None; S.hots={}; S.ptc=0; S.nr=0; S.tide=None; S.link=0; S.F=S.opt.get('F',S.F); S.dq=[] if S.opt.get('nodisp') else list(g['dispels']); E=[]
        for m in S.role:
            E+=[(t,0,m,a*S.f) for t,a in S.loss[m]]+[(t,2 if x else 1,m,a) for t,a,x in S.other[m]]
        E.sort(); i=0; end=until or g['n']; busy=0; t=0.; dt=.1; nes=0; hot=0; S.rows_used=collections.Counter()
        while t<end:
            S.now=t; S._lk.clear(); S.stand=int(1000*(t-g['draw'])) if t>g['draw'] else 0; S.gather=1 if t<g['draw'] else 0
            while i<len(E) and E[i][0]<=t:
                _,k,m,a=E[i]; i+=1
                if m in S.dead: continue
                if k: e=min(a,S.max[m]-S.hp[m]); S.hp[m]+=e; S.hs[int(t)][k]+=e; continue
                if S.link>t:
                    u=[x for x in S.role if S.up(x)]; pct=sum(S.hp[x] for x in u)/sum(S.max[x] for x in u)
                    for x in u: S.hp[x]=S.max[x]*pct
                    a*=.9
                if S.ma[m].get(207400,0)>t: a*=.91
                if a>=S.hp[m]*.5 and False: pass
                S.need+=a; S.hp[m]-=a; S.hs[int(t)][0]+=a
                if S.role[m]=='t' and t>nes: S.heal(m,(11+30*S.mast(m))*1e3*(1 if S.F else .7),379); nes=t+1.6
                if S.hp[m]<=0:
                    if m not in S.guard and S.role[m]=='h': S.guard.add(m); S.hp[m]=.2*S.max[m]+4e5*0; continue
                    S.dead[m]=t; S.hp[m]=0
                    if m==S.h: end=min(end,t+.1)
            if S.pend and S.pend[0]<=t: S.land()
            inj=lambda n:(lambda v,w:(S.rng.sample(v,len(v))+S.rng.sample(w,len(w)))[:n])([m for m in S.role if S.up(m) and S.hp[m]<S.max[m]],[m for m in S.role if S.up(m) and S.hp[m]>=S.max[m]])
            for T in S.totem:
                if T[0]<=t<T[1]:
                    T[0]+=T[5]
                    for j,m in enumerate(inj(T[2])): S.heal(m,T[3]*(1+.35*S.mast(m))*(.3 if j==T[2]-1 else 1),T[4])
            if S.rain>t and S.nr<=t:
                S.nr+=1.3
                for m in S.role:
                    if S.up(m) and (S.role[m]=='t' or S.rng.random()<.82): S.heal(m,(8.5+5*S.mast(m))*1e3*(1.2 if S.F else 1),73921)
            if S.tide and S.tide[0]<=t<S.tide[1]:
                S.tide[0]+=1.7
                for m in S.role: S.heal(m,45e3*(1+.4*S.mast(m)),114942) if S.up(m) else None
            if t>=hot:
                hot=t+2.3
                for m,x in list(S.hots.items()):
                    if x>t: S.heal(m,(5.5+3*S.mast(m))*1e3,61296)
                S.extra=[x for x in S.extra if x[1]>t][-12:]
                for x in {x[2] for x in S.extra}: S.heal(x,(4+3*S.mast(x))*1e3*(1 if S.F else .7),382024,S.F)
            u=[S.hpp(m) for m in S.role if S.up(m)]
            if u: b=min(3,int((100-min(u))/20)); S.low[b]+=dt; S.hs[int(t)][3]=sum(u)/len(S.role)
            if S.pend and S.opt.get('swap') and S.pend[0]-t>.4 and S.h not in S.dead:
                T=S.pend[2]; e=[m for m in S.role if S.up(m) and m!=T and (S.proj(m)<=0 or (S.hpp(m)<=80 and S.proj(m)<=20) or (S.hpp(m)<=50 and S.proj(m)<=35))]
                if e and (S.pend[1] in(188443,188196,51505) or (not S.up(T) or S.proj(T)>45)) and (S.ready(61295) or S.ready(73685) or S.ready(378081) or 1267089 in S.auras):
                    S.cnt['swap']+=1; S.pend=None; busy=t
            if t>=busy and not S.pend and S.h not in S.dead and t>=g.get('t0',0):
                if S.rng.random()<S.opt.get('idle',.10): busy=t+1.; 
                else:
                    for n in range(4):
                        x=S.choose()
                        if not x: break
                        d=S.cast(*x)
                        if d>0: busy=t+d; break
            t+=dt
        return S
    guard=property(lambda S:S.__dict__.setdefault('_g',set()))
    def choose(S):
        for sp,kind,g,te,l in S.R:
            T=None
            if kind=='P':
                m=re.search(r'target_(?:projected_)?hp_pct <= (\d+)',l); T=S.party(int(m.group(1)) if m else 100)
                if T is None: continue
            if eval(g,{'S':S,'T':T}):
                if not S.ready(sp): continue
                x=eval(te,{'S':S,'T':T})
                if x is None: continue
                S.rows_used[l[:150]]+=1
                return sp,x
        return None
