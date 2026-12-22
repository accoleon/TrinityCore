"""One shape for both sides: a side is dict(name, level, who{player: spec}, D[(t,player,spell,creature,amount,periodic,white,ground)], P[(t,player,spell,name,target)] pressed casts, dead{player:[(a,b)]})."""
import pickle, collections as C, statistics as st, json
OFF={'Pummel','Kick','Skull Bash','Spear Hand Strike','Gift of the Ox','Sprint',"Tiger's Fury",'Barkskin','Avatar','Charge','Spell Reflection','Die by the Sword','Evasion','Cloak of Shadows','Feint','Adrenaline Rush','Survival Instincts','Purifying Brew','Celestial Infusion','Black Ox Brew','Provoke','Fortifying Brew','Heroic Leap','Battle Stance','Defensive Stance','Frenzied Regeneration',"Voracious Heart of Ula'tek",'Snowdrift','Rallying Cry','Sweeping Strikes','Preparation','Tricks of the Trade',"Tiger's Lust",'Harpoon','Prowl','Incarnation: Avatar of Ashamane','Shadowmeld','Liquid Luster','Potion of Recklessness','Concentrated Silvermoon Health Potion',"Light's Potential",'Blood Fury','Berserking','Shadowstep','Grappling Hook','Roll','Keep It Rolling','Healthstone','Demonic Healthstone','Bloodlust','Heroism','Fireblood','Ancestral Call','Taunt','Intimidating Shout2'}
R=pickle.load(open('/tmp/gs/refa.pkl','rb'))
name={}
for r in R.values(): name.update({c[3]:c[4] for c in r['casts'] if c[4]})
name.update({5308:'Execute',280735:'Execute',281000:'Execute',13877:'Blade Flurry',446035:'Bladestorm',106839:'Skull Bash',1261867:'Heart of the Wild',2908:'Soothe',5938:'Shiv',119381:'Leg Sweep',6552:'Pummel',1766:'Kick',116705:'Spear Hand Strike',441591:'Ravage',441776:'Coup de Grace',6673:'Battle Shout',1126:'Mark of the Wild',2782:'Remove Corruption',768:'Cat Form',5487:'Bear Form',386164:'Battle Stance',386208:'Defensive Stance',202168:'Impending Victory',274837:'Feral Frenzy'})
SPECS=('Arms','Feral','Outlaw','Brewmaster')
def pressed(rows):
    """rows (t,player,spell,name,target) sorted: one press each. Twice-logged casts, casts triggered by another cast (Pistol Shots of Fan the Hammer
    under 0.3 s behind a cast, Mortal Strikes inside a Bladestorm) are left out."""
    out=[]; last={}; bs={}; prev={}
    for r in rows:
        t,p,s,n=r[:4]
        if n in('Gift of the Ox','Melee') or n is None and s==1: continue
        if t-last.get((p,n),-9)<.35: last[p,n]=t; continue
        last[p,n]=t
        if n=='Bladestorm': bs[p]=t
        if n=='Mortal Strike' and t-bs.get(p,-9)<6 and (p not in prev or prev[p][1] in('Bladestorm','Mortal Strike')): prev[p]=(t,n); continue
        if n=='Pistol Shot' and p in prev and t-prev[p][0]<.5: continue
        if n not in OFF: prev[p]=(t,n)
        out.append(r)
    return out
def refs(lo=20):
    for x,r in R.items():
        if r['level']<lo: continue
        who={p:i['spec'].split('-')[-1] for p,i in r['players'].items()}
        yield dict(name=x,level=r['level'],who=who,D=[(t,p,a,k,am,tk,a==1,pet) for t,p,a,k,am,tk,h,pet in r['damage']],
            P=pressed([(t,p,a,n,k) for t,p,ty,a,n,k,*_ in r['casts'] if ty=='cast']),dead=C.defaultdict(list),raw=r)
def ours(f='/tmp/gs/all24.pkl'):
    K=pickle.load(open(f,'rb'))
    for i,k in K.items():
        who=k['members']; D=[];P=[];cd=[];dead=C.defaultdict(list);op={}
        for t,g,f,x,y,d in k['rows']:
            if f=='damage.done':
                if d['target_entry']: D.append((t,g,d['spell'],d['target_guid'],d['amount'],d['kind']=='periodic',d['kind'] not in('spell','periodic'),d['kind']))
            elif f in('rotation.cast_verified','rotation.cast_unverified'):
                if f.endswith('unverified') and d.get('why')=='cancelled_by_core': continue
                P.append((t-d.get('read_ms',300)/1000,g,d['spell'],name.get(d['spell'],str(d['spell'])),d.get('target_entry')))
            elif f=='cooldown.cast': cd.append((t,g,d['spell'],name.get(d['spell'],str(d['spell'])),d.get('target_entry')))
            elif f=='death.died': op.setdefault(g,t)
            elif f=='death.revived' and g in op: dead[g].append((op.pop(g),t))
        for g,t in op.items(): dead[g].append((t,1e9))
        have=C.defaultdict(list)
        for t,g,s,n,_ in P: have[g,n].append(t)
        P+=[c for c in cd if not any(abs(c[0]-a)<1.2 for a in have[c[1],c[3]])]
        P.sort(key=lambda r:r[0])
        yield dict(name=k['name'],level=k['level'],who=who,D=D,P=pressed(P),dead=dead,raw=k)
def crowd(s,lo=10):
    """seconds in which the party strikes `lo` and more creatures, and the stands they make: [(a,b)], a gap of five seconds ends one"""
    h=C.defaultdict(set)
    for r in s['D']: h[int(r[0])].add(r[3])
    big={q for q,v in h.items() if len(v)>=lo}; out=[];cur=None
    for q in sorted(big):
        if cur and q-cur[1]<=5: cur[1]=q
        else: cur=[q,q]; out.append(cur)
    return h,big,[(a,b+1) for a,b in out if b-a>=5]
def alive(s,p,t): return not any(a<=t<b for a,b in s['dead'][p])
