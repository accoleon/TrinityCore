"""Staggered share per kind of hit and the Brewmaster's damage taken per minute: the reference, our archived hits as
recorded, and the same hits replayed through the changed rules.
Usage: stagger_table.py SCRATCH_DIR   (ref-*.json, hits-*.json and the unpacked df/dg/dj telemetry databases)"""
import sqlite3,json,collections,statistics as st,sys
S=sys.argv[1]; RIP='Rq8vjW6TXLaMwYPA'
AGI,K=2420.0,3430*1.321
def rule(missing,armor,shuffle=True):
    r=AGI*1.13*1.1*(3.43 if shuffle else 1)*(1+.8*missing); s=r/(r+K); return s if armor else s*.58
def kind(spell,school,armor):
    if spell in(0,1): return 'melee'
    if school&1: return 'physical, reduced by armor' if armor else 'physical, ignores armor'
    return 'magic, Feast of Misery' if spell==1238725 else 'magic, other'
o=json.load(open(f'{S}/ref-{RIP}.json')); ab={int(k):v for k,v in o['ab'].items()}
hits=json.load(open(f'{S}/hits-{RIP}.json')); T=o['tank'][0]
names=collections.defaultdict(set)
for k,v in ab.items(): names[v[0]].add(k)
def active(ts,gap=10000): ts=sorted(ts); return sum(min(b-a,gap) for a,b in zip(ts,ts[1:]) if b-a<gap)/60000
ref=collections.defaultdict(list); byspell=collections.defaultdict(list); fallsch={}
unit=0; tick=0; ts=[]
for d,s,tot in hits:
    i=d['abilityGameID']; ts.append(d['timestamp'])
    if i==124255: tick+=d['amount']; continue
    if tot<=0: continue
    byspell[i].append((s,tot)); unit+=d['amount']
arm={}
for i,v in byspell.items():
    sch=int(ab.get(i,('?',1))[1] or 1); m=st.median(a/b for a,b in v)
    arm[i]=m>.55
    if sch==0 or i==3 or m==0: continue
    for s,tot in v: ref[kind(i,sch,arm[i])].append(s/tot)
m=active(ts); R=(unit/m,tick/m)
print('reference: active min %.1f, direct %.2fM/min, stagger ticks %.2fM/min, sum %.2fM/min'%(m,R[0]/1e6,R[1]/1e6,sum(R)/1e6))
before=collections.defaultdict(list); after=collections.defaultdict(list); unknown=collections.Counter(); runs=[]
for db in('df','dg','dj'):
    c=sqlite3.connect(f'file:{S}/{db}.sqlite?mode=ro',uri=True)
    per=collections.defaultdict(lambda:collections.Counter()); tt=collections.defaultdict(list)
    for g,t,p in c.execute("select guid,t,payload from event where type='taken' and guid in(select guid from bot where class=10)"):
        x=json.loads(p); sp=x['spell']; q=per[g]; tt[g].append(t)
        if sp==124255: q['tick']+=x['health_removed']; continue
        if x['damage']+x['absorbed']<=0: continue
        mult=x['damage_mult'] or 1
        raw=x['damage']/mult+x['absorbed']
        if sp and sp not in arm: unknown[sp]+=1
        a=arm.get(sp,not x['school']&~1) if sp else True
        k=kind(sp,x['school'],a)
        double=sp==1238725
        if double: raw=x['damage']/mult+x['absorbed']/2 if x['staggered']/raw>.6 else raw
        miss=max(0,min(1,1-(x['hp']+x['health_removed'])/x['max_hp']))
        shuffle='215479' in x.get('taken_auras','215479')
        n=rule(miss,a,shuffle); other=max(0,x['absorbed']-x['staggered'])
        nd=max(0,raw*(1-n)-(0 if double else other))
        if x['staggered']>0 or sp==0:
            before[k].append(x['staggered']/(x['damage']/mult+x['absorbed'])); after[k].append(n)
            q['in0']+=x['staggered']; q['in1']+=raw*n; q['hit0']+=raw; q['hit1']+=raw
        else: nd=x['damage']/mult
        q['d0']+=x['health_removed']; q['d1']+=nd
    for g,q in per.items():
        m=active(tt[g])
        if m<5: continue
        t1=q['tick']*q['in1']/max(1,q['in0'])
        runs.append((db,g,m,q['d0']/m,q['tick']/m,q['d1']/m,t1/m))
print('%-28s %10s %10s %10s   (median share %%, n reference / ours)'%('kind of hit','reference','ours before','ours after'))
for k in('melee','physical, reduced by armor','physical, ignores armor','magic, Feast of Misery','magic, other'):
    f=lambda v:st.median(v)*100 if v else float('nan')
    print('%-28s %10.1f %10.1f %10.1f   %d / %d'%(k,f(ref[k]),f(before[k]),f(after[k]),len(ref[k]),len(before[k])))
print('spells of ours the reference does not log (classed by school):',dict(unknown.most_common(8)))
print('\nper bot tank with at least 5 active minutes: direct + ticks = M/min before | after')
for db,g,m,a,b,c1,d in runs: print(f'{db} {g} {m:5.1f} min  {a/1e6:.2f} + {b/1e6:.2f} = {(a+b)/1e6:.2f} | {c1/1e6:.2f} + {d/1e6:.2f} = {(c1+d)/1e6:.2f}')
f=lambda i:st.median(r[i] for r in runs)/1e6
print('median  direct %.2f ticks %.2f | after direct %.2f ticks %.2f; sum before %.2f after %.2f reference %.2f'%(f(3),f(4),f(5),f(6),st.median(r[3]+r[4] for r in runs)/1e6,st.median(r[5]+r[6] for r in runs)/1e6,sum(R)/1e6))
