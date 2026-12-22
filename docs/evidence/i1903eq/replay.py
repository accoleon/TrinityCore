"""The archived Brewmasters' health replayed event by event: hits, heals and the Stagger pool, with the rules as recorded and as changed.
Usage: replay.py SCRATCH_DIR [DAMAGE_SHARE]   (ref-Rq8vjW6TXLaMwYPA.json, hits-*.json and the unpacked df/dg/dj telemetry databases)
DAMAGE_SHARE scales the tank's own damage, and with it Leech and Vital Flame, in the last column (fewer Keg Smashes: below 1).
Recorded: the logged hits, ticks and raw heals on the simulated health; it must reproduce the logged effective heals.
Stagger: i1903ei's share and level rules on every hit (the state this branch starts from); heals keep their recorded size.
Heals:   Stagger, and Leech in pulses, Vital Flame's sources, Oxen Fortitude, Touch of Death's pool, Celestial Fortune at the
         chance of the +24 stage sheet.
The healer's and other players' heals stay as recorded: a healer who reacts to the lower health is not modelled."""
import sqlite3,json,collections,statistics as st,sys
S=sys.argv[1]; OUT=float(sys.argv[2]) if len(sys.argv)>2 else 1.0; RIP='Rq8vjW6TXLaMwYPA'
CF,VF,GP,GO,LE,DR,SU=216521,1263408,383701,124507,143924,1265145,1271045
NAMES={CF:'Celestial Fortune',VF:'Vital Flame',GP:"Gai Plin's Imperial Brew",GO:'Gift of the Ox',LE:'Leech',DR:'Refreshing Drink',SU:'Harmonic Surge'}
AGI,K=2420.0,3430*1.321; LEECH=.0804; CF_CHANCE=.421
NOFLAME={1310088,1286970,1287663,450820}; FLAME={1301418,1292919,123725,450763,387621,1301619,1271011,115181,148135,115129,117952}
PCT_HEALS={LE,1231418,1232065,CF}
o=json.load(open(f'{S}/ref-{RIP}.json')); T=o['tank'][0]; H=json.load(open(f'{S}/hits-{RIP}.json'))
ab={int(k):v for k,v in o['ab'].items()}; by=collections.defaultdict(list); rawref=0
for d,s,tot in H:
    if d['abilityGameID']!=124255:
        rawref+=tot
        if tot>0: by[d['abilityGameID']].append(s/tot)
arm={i:st.median(v)>.55 for i,v in by.items()}
def share(missing,armor,shuffle):
    r=AGI*1.13*1.1*(3.43 if shuffle else 1)*(1+.8*missing); s=r/(r+K); return s if armor else s*.58
def replay(ev,mode):
    new=mode!='recorded'; heals=mode=='heals'
    eff=collections.Counter(); raws=collections.Counter(); hp=mx=None; pool=tick=0.; ntick=None; pend=0.; npulse=None; niuzao=-1; raw=direct=ticks=0.; last=0; zero=0; hurt=0
    fl=collections.Counter()
    for _,_,k,x in ev:
        if k=='done': fl['no' if x['spell'] in NOFLAME else 'yes' if x['spell'] in FLAME else '-']+=x['amount']
    vfs=fl['yes']/max(1,fl['yes']+fl['no']) if heals else 1
    if heals: vfs*=OUT
    def heal(sp,a,own=True):
        nonlocal hp
        if hp is None: return
        e=min(a,mx-hp); hp+=e
        if own: eff[sp]+=e; raws[sp]+=a
        if heals and sp not in PCT_HEALS and sp!=LE: heal(CF,.7*CF_CHANCE*a)
    def hurtby(a):
        nonlocal hp,zero
        hp-=a
        if hp<=0: zero+=1; hp=.5*mx
    for t,g,k,x in ev:
        if new and ntick is not None:
            while pool>0 and ntick<=t:
                d=min(tick,pool); pool-=d; a=d*(.6 if ntick<niuzao else 1); hurtby(a); ticks+=a; ntick+=500
        if heals and npulse is not None:
            while npulse<=t:
                if hp is not None and hp<mx and pend>0: heal(LE,pend)
                pend=0.; npulse+=1200
        if k=='taken':
            mx=x['max_hp']; pre=x['hp']+x['health_removed']
            if hp is None or (t-last>10000 and pre>=mx*.999): hp=mx; pool=0. if t-last>15000 else pool
            hp=min(hp,mx); last=t
            if npulse is None: npulse=t
            tot=x['damage']+x['absorbed']
            if x['spell']==124255:
                if not new: hurtby(x['health_removed']); ticks+=x['health_removed']
                continue
            if tot<=0: continue
            mult=x['damage_mult'] or 1; r=x['damage']/mult+x['absorbed'] if new else tot
            if not new: raw+=tot; hurtby(x['health_removed']); direct+=x['health_removed']; continue
            if x['spell']==1238725 and x['staggered']/r>.6: r=x['damage']/mult+x['absorbed']/2; oth=0
            else: oth=max(0,x['absorbed']-x['staggered'])
            raw+=r
            if x['staggered']>0 or x['spell']==0:
                n=share(1-hp/mx,arm.get(x['spell'],not x['school']&~1) if x['spell'] else True,'215479' in x.get('taken_auras','215479'))
                s=r*n; pool+=s; tick=pool/20
                if ntick is None or ntick<t: ntick=t+500
            else: s=0
            d=max(0,r-s-oth); hurtby(d); direct+=d
        elif k=='clear' and new:
            if x['spell']==451253: pool=max(0,pool-x['amount']); tick=pool/20
            elif x['spell'] in(119582,388505) and x['pool_before']>0:
                c=pool*min(1,x['amount']/x['pool_before']); pool-=c; tick*=(pool/(pool+c) if pool+c else 0)
                if x['spell']==119582:
                    heal(GP,.25*c)
                    if heals and t<niuzao: pend+=LEECH*c
        elif k=='cast' : niuzao=t+25000
        elif k=='done':
            if heals:
                pend+=LEECH*OUT*x['amount']
                if x['spell']==322109 and x['amount']>0: pool=tick=0.
        elif k=='heal':
            sp=x['spell']
            if new and sp==GP: continue
            if heals and sp in(LE,CF): continue
            heal(sp,x['amount']*(vfs if sp==VF else 1),x['own'])
    return dict(eff=eff,raws=raws,raw=raw,direct=direct,ticks=ticks,zero=zero)
res={m:collections.Counter() for m in('logged','recorded','stagger','heals')}; per=collections.defaultdict(lambda:collections.defaultdict(list)); agg={m:collections.Counter() for m in res}
rows=[]
for db in('df','dg','dj'):
    q=sqlite3.connect(f'file:{S}/{db}.sqlite?mode=ro',uri=True)
    tanks=[g for g,in q.execute('select guid from bot where class=10')]; gn={f'Player-1-{g:08X}':g for g in tanks}
    ev=collections.defaultdict(list); kind={('damage','taken'):'taken',('damage','stagger_cleared'):'clear',('damage','done'):'done',('damage','white'):'done',('heal','done'):'heal',('rotation','cast_verified'):'cast'}
    for i,t,g,f,ty,p in q.execute("select id,t,guid,feature,type,payload from event where subsystem='Combat' and ((feature='damage' and type in('taken','stagger_cleared','done','white')) or (feature='heal' and type='done') or (feature='rotation' and type='cast_verified' and payload like '{\"spell\":132578,%')) order by id"):
        k=kind[f,ty]
        if k=='heal':
            x=json.loads(p); tg=gn.get(x['target_guid'])
            if tg: x['own']=g==tg; ev[tg].append((t,tg,k,x))
        elif g in gn.values():
            x=json.loads(p)
            if k=='done' and 'amount' not in x: x['amount']=x.get('damage',0); 
            x.setdefault('spell',0); ev[g].append((t,g,k,x))
    for g in tanks:
        E=ev[g]; hits=[x for x in E if x[2]=='taken' and x[3]['spell']!=124255 and x[3]['damage']+x[3]['absorbed']>0]
        if len(hits)<150: continue
        lg=collections.Counter()
        for _,_,k,x in E:
            if k=='heal' and x['own']: lg[x['spell']]+=x['effective']
        row={'logged':lg}
        for m in('recorded','stagger','heals'):
            r=replay(E,m); row[m]=r
            for s,v in r['eff'].items(): res[m][s]+=v
            for s,v in r['raws'].items(): agg[m]['raw',s]+=v
            for s in('raw','direct','ticks','zero'): agg[m][s]+=r[s]
        for s,v in lg.items(): res['logged'][s]+=v
        rows.append((db,g,row))
agg['logged']['raw']=agg['recorded']['raw']
refc=collections.Counter()
for h in o['hl']:
    if h.get('targetID')==T and h['sourceID']==T and h['type']=='heal': refc[h['abilityGameID']]+=h.get('amount',0)
print(len(rows),'tanks; own heals, effective, per 100 of the hits before absorbs')
print('%-28s %9s %9s %9s %9s %9s'%('','logged','recorded','stagger','heals','reference'))
for s,n in NAMES.items(): print('%-28s'%n,*('%9.2f'%(100*res[m][s]/agg[m]['raw']) for m in('logged','recorded','stagger','heals')),'%9.2f'%(100*(refc[s]+(refc[178173] if s==GO else 0))/rawref))
print('%-28s'%'all own heals',*('%9.2f'%(100*sum(res[m].values())/agg[m]['raw']) for m in('logged','recorded','stagger','heals')),'%9.2f'%(100*sum(refc.values())/rawref))
print('%-28s'%'overheal %, all own heals','%9s'%'',*('%9.0f'%(100-100*sum(res[m].values())/sum(v for k,v in agg[m].items() if isinstance(k,tuple))) for m in('recorded','stagger','heals')))
print('%-28s'%'direct damage + ticks',' '*9,*('%9.1f'%(100*(agg[m]['direct']+agg[m]['ticks'])/agg[m]['raw']) for m in('recorded','stagger','heals')))
print('%-28s'%'times at 0 health',' '*9,*('%9d'%agg[m]['zero'] for m in('recorded','stagger','heals')))
md=lambda m:st.median(100*sum(r[m]['eff'].values())/r[m]['raw'] for _,_,r in rows)
print('median per tank, all own heals per 100: recorded %.1f, stagger %.1f, heals %.1f'%(md('recorded'),md('stagger'),md('heals')))
