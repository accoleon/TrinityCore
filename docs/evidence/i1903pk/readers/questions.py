"""Questions 1 to 6 on the recorded escapes, per key."""
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()):
    from uptime import *
import statistics as st
N=8; C=collections.Counter
def spell(p): return p['haz'].get('spell') or p['haz'].get('source') or '?'
def cost(eps):
    s=[lost(g,a,b+1000) for g,a,b,p in eps]; s=[x for x in s if x]; return sum(x[0] for x in s)/N,sum(x[1] for x in s)/N/1e6
def merged(eps):
    out=[]
    for e in sorted(eps,key=lambda e:(e[0],e[1])):
        if out and out[-1][0]==e[0] and e[1]<=out[-1][2]+1000: out[-1][2]=max(out[-1][2],e[2])
        else: out.append(list(e))
    return out
def hits(g,a,b,sid=None): return sum(d['damage']+d.get('absorbed',0) for t,ty,d in TK[g] if a<=t<=b and (sid is None or d['spell']==sid))
TK=collections.defaultdict(list)
for t,g,ty,d,x,y in D['taken']: TK[g].append((t,ty,d))
HZ=collections.defaultdict(list)
for t,g,ty,d,x,y in D['hazard']: HZ[g].append((t,d,x,y))
walks=[e for e in E if e[3]]
print('per key: episodes %.0f, with a walk %.0f'%(len(E)/N,len(walks)/N))
# 1: sides
packs=collections.defaultdict(list)
for t,g,ty,d,x,y in D['stand']:
    u=[tuple(map(float,q.split(':')[1:3])) for q in d['units'].split(',') if q.count(':')>=3]
    if u and d['fighting']: packs[party(g)].append((t,(sum(a for a,b in u)/len(u),sum(b for a,b in u)/len(u)),len(u)))
PT={p:[r[0] for r in v] for p,v in packs.items()}
def pack(p,t):
    i=bisect.bisect_left(PT[p],t); c=[packs[p][j] for j in (i-1,i) if 0<=j<len(PT[p]) and abs(PT[p][j]-t)<2500]
    return min(c,key=lambda r:abs(r[0]-t)) if c else None
by=collections.defaultdict(list)
for e in walks: by[party(e[0])].append(e)
opp=[];same=[];drag=[];follow=0;tk=0
for p,v in by.items():
    for e in v:
        if role(e[0])!='tank': continue
        tk+=1; a,b=pack(p,e[1]),pack(p,e[2]+2000)
        if not a: continue
        s=e[3][-1]['spot']; ta=math.atan2(s[1]-a[1][1],s[0]-a[1][0])
        moved=hyp(a[1],b[1]) if b and a[2]==b[2] else None
        if moved is not None: drag.append(moved)
        for f in v:
            if role(f[0]) in MELEE-{'tank'} and abs(f[1]-e[1])<=1000:
                q=f[3][-1]['spot']; d=abs(math.remainder(ta-math.atan2(q[1]-a[1][1],q[0]-a[1][0]),2*math.pi)); (opp if d>math.radians(120) and hyp(s,q)>8 else same).append(f)
        if moved and moved>3: follow+=any(role(f[0]) in MELEE-{'tank'} and e[1]+500<f[1]<e[2]+3000 for f in v)
print('Q1 tank escapes %.0f a key; melee moved within 1 s: other side of the pack %.1f, same side %.1f; lost swing s / M damage a key: other side %.1f / %.2f, same side %.1f / %.2f'%(tk/N,len(opp)/N,len(same)/N,*cost(merged(opp)),*cost(merged(same))))
print('   pack centre moved in a tank escape + 2 s: med %.1f yd, over 3 yd %.0f %% (%d with a reading); of these a melee had to move after it %.1f a key'%(st.median(drag),100*sum(x>3 for x in drag)/len(drag),len(drag),follow/N))
# 2: a spot covered by a hazard aimed at another member
cov=[];n2=0
for g,a,b,ps in walks:
    for p in ps:
        n2+=1
        for t,d,x,y in HZ[g]:
            if p['t']+100<t<p['t']+3000 and d['what']=='ground' and d['point'] and d['hazard_x'] and hyp(p['spot'],(d['hazard_x'],d['hazard_y']))<=d['radius']+2.5 and (d['hazard_x'],d['hazard_y'])!=(p['haz'].get('hazard_x'),p['haz'].get('hazard_y')):
                h=(d['hazard_x'],d['hazard_y']); t0=t-150
                near=sorted((hyp(T[m].at(t0),h),m) for m in PARTIES[party(g)] if T[m].at(t0))
                if near and near[0][1]!=g: cov.append((g,t,d['spell'],d['spell_id'],near[0][0],hits(g,t,t+2500,d['spell_id']))); break
print('Q2 picks %.0f a key; spot covered within 3 s by a hazard aimed at another member %.1f a key: %s; damage it did %.2f M a key'%(n2/N,len(cov)/N,C(c[2] for c in cov).most_common(5),sum(c[5] for c in cov)/N/1e6))
# 3: repeats
cz=C();sp=collections.defaultdict(C);gap=[];rep=collections.defaultdict(list)
P=collections.defaultdict(list)
for g,a,b,ps in walks:
    for p in ps: P[g].append(p)
for g,v in P.items():
    for p,q in zip(v,v[1:]):
        if q['t']-p['t']>3000: continue
        between=[d for t,d,x,y in HZ[g] if p['t']<=t<=q['t']]
        h1,h2=p['haz'],q['haz']; place=lambda h:(round(h.get('hazard_x') or 0),round(h.get('hazard_y') or 0)) if h.get('point') else 0
        w=[d['what'] for d in between]
        c='spot blocked' if 'spot_blocked' in w else 'new hazard, other spell' if spell(p)!=spell(q) else 'new area of the same spell' if place(h1)!=place(h2) else 'walk replaced by another movement' if 'escape_again' in w else 'same hazard, spot no longer clear'
        cz[c]+=1; rep[c].append((q['g'],q['t'],q['t']+1500,[q])); sp[c][spell(q)]+=1; gap.append(q['t']-p['t'])
tot=sum(cz.values()); print('Q3 repeats within 3 s %.0f a key (%.0f %% of the picks)'%(tot/N,100*tot/n2)); 
for c,k in cz.most_common(): print('   %-36s %5.1f a key, swing s %.1f, damage %.2f M'%(c,k/N,*cost(merged(rep[c]))),sp[c].most_common(6))
LG=collections.defaultdict(list)
for t,g,c,x,y in D['legs']: LG[g].append((t,c,x,y))
who=C();ag=0
for g,v in HZ.items():
    lt=[l[0] for l in LG[g]]
    for t,d,x,y in v:
        if d['what']=='escape_again':
            ag+=1; i=bisect.bisect_right(lt,t); c=[l for l in LG[g][max(0,i-20):i] if t-l[0]<6000 and math.hypot(l[2]-d['move_x'],l[3]-d['move_y'])<3]
            who[c[-1][1] if c else ('same place, new path' if math.hypot(d['spot_x']-d['move_x'],d['spot_y']-d['move_y'])<3 else 'unknown')]+=1
print('   escape_again %.0f a key, the movement in its place: %s'%(ag/N,who.most_common(8)))
# 4: late
late=[(g,t,d) for g,v in HZ.items() for t,d,x,y in v if d.get('late')]
print('Q4 late %.1f a key:'%(len(late)/N),C(d.get('spell') for g,t,d in late).most_common(6)); ot=[(g,t,d) for g,t,d in late if d.get('spell_id')!=1297701]
print('   others than Rotten Ground:',[(role(g),d.get('spell'),d.get('cast_left_ms'),round(d.get('path_yd',0),1),round(d.get('budget_yd',0),1),hits(g,t,t+3000,d.get('spell_id'))) for g,t,d in ot])
rg=[(g,t,d) for g,t,d in late if d.get('spell_id')==1297701]; short=[d['path_yd']-d['budget_yd'] for g,t,d in rg]
print('   Rotten Ground: %.1f a key hit by the first tick; short by med %.1f yd; an exit under the budget existed for the nearest edge (radius + 1.5 + 0.3 - yards from its middle) in %.0f %%'%(sum(hits(g,t,t+1600,1297701)>0 for g,t,d in rg)/N,st.median(short),100*st.mean([d['radius']+1.8-d['hazard_yd']<=d['budget_yd'] for g,t,d in rg])))
# 5: healer reach and sight
aft=[0,0,0];base=[0,0]
for g,a,b,ps in walks:
    p=party(g); h=PARTIES[p][1]
    for m in (PARTIES[p] if g==h else [g]):
        if m==h: continue
        x,y=T[h].at(b),T[m].at(b)
        if x and y: aft[0]+=1; aft[1]+=hyp(x,y)>40
los=[(t,g) for t,g,ty,d,x,y in D['sight'] if d['what'] in('start','change') and not d['healer_los']]
EA=collections.defaultdict(list)
for g,a,b,ps in walks: EA[g].append((a,b))
after=sum(any(a<=t<=b+2000 for q in (g,PARTIES[party(g)][1]) for a,b in EA[q]) for t,g in los)
for p,v in F.items():
    if p>7: continue
    for a,b in v:
        for t in range(int(a),int(b),1000):
            x=T[PARTIES[p][1]].at(t)
            for m in PARTIES[p]:
                y=T[m].at(t)
                if m!=PARTIES[p][1] and x and y: base[0]+=1; base[1]+=hyp(x,y)>40
dead=[(t,g) for t,g,ty,d,x,y in D['death']]
print('Q5 healer over 40 yd from a member as an escape ends: %.1f a key (%.1f %% of %d), in a fight at any second %.1f %%; sight to the healer lost %.0f a key, %.0f of them in or within 2 s of an escape of either'%(aft[1]/N,100*aft[1]/aft[0],aft[0],100*base[1]/base[0],len(los)/N,after/N))
print('   deaths %.1f a key, of a member within 4 s after its escape or the healer\'s: %.1f'%(len(dead)/N,sum(any(a<=t<=b+4000 for q in (g,PARTIES[party(g)][1] if 0<=party(g)<8 else g) for a,b in EA[q]) for t,g in dead)/N))
# 6: casts given up
r=C();sec=0
for g,v in HZ.items():
    for t,d,x,y in v:
        if d['what']!='cancel_cast' or d.get('source')=='carried': continue
        h=[e for u,e,_,_ in v if abs(u-t)<400 and 'cast_left_ms' in e]; e=h[0] if h else None
        need=(e['path_yd']/7*1000+400) if e else None
        ok=e and e['cast_left_ms']>0 and d['left_ms']+need<=e['cast_left_ms']
        r[(role(g),'could finish' if ok else 'no time left' if e and e['cast_left_ms']>0 else 'no end known')]+=1; sec+=d['left_ms']
print('Q6 casts given up for an escape a key:',{' '.join(k):round(n/N,1) for k,n in r.items()})
