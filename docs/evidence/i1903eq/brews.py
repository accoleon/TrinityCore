"""Seconds of Brew recharge each cached Brewmaster earns under our rules against what its Purifying Brew and Celestial Infusion casts spend.
Time at full charges is recharge the player left unused. Usage: brews.py SCRATCH_DIR"""
import json,sys,collections,statistics as st
S=sys.argv[1]
def sim(cs,cd,maxc,red,resets,t0,t1):
    """cs casts; red [(t,s)]; returns idle share and the casts the rules could not pay for"""
    ev=[(t,0,0) for t in cs]+[(t,1,s) for t,s in red]+[(t,2,0) for t in resets]; ev.sort()
    ch=maxc; prog=0.; last=t0; idle=0.; short=0; deficit=[]
    for t,k,s in ev+[(t1,3,0)]:
        dt=t-last; last=t
        if ch>=maxc: idle+=dt; prog=0
        else: prog+=dt
        if k==1 and ch<maxc: prog+=s
        while ch<maxc and prog>=cd: ch+=1; prog=prog-cd if ch<maxc else 0
        if k==2: ch=maxc; prog=0
        if k==0:
            if ch<=0: short+=1; deficit.append(cd-prog); prog=0; ch=1
            ch-=1
    return idle/(t1-t0),short,deficit
for code in('Rq8vjW6TXLaMwYPA','vR8tTGzc4XkYZJBN','GTX9FJpVA7yBbQYc'):
    o=json.load(open(f'{S}/ref-{code}.json')); T=o['tank'][0]
    c=collections.defaultdict(list)
    for x in o['cs']:
        if x['type']=='cast' and x['sourceID']==T: c[x['abilityGameID']].append(x['timestamp']/1000)
    bc=[(b['timestamp']/1000,b['type']) for b in o['bf'] if b['abilityGameID']==228563]
    spent=collections.Counter(); combo=set()
    for t,ty in bc:
        if ty!='removebuff': continue
        n=min(((abs(t-x),s,x) for s in(121253,100780,115181,205523) for x in c[s]),default=None)
        if n and n[0]<.15: spent[n[1]]+=1; combo.add((n[1],n[2])) 
        else: spent['ran out']+=1
    dod=[d['timestamp']/1000 for d in o['dt'] if d['type']=='damage' and d.get('hitType') in(0,7)]
    t0,t1=o['meta']['startTime']/1000,o['meta']['endTime']/1000
    print(code[:4],'Blackout Combo spent by',dict(spent))
    for nm,dodge in(('full reduction per dodge',.5),('no dodge reduction',0.)):
        red=[(x,3+(2+0 if (121253,x) in combo else 0)) for x in c[121253]]+[(x,1+FP) for FP in(1.,) for x in c[100780]]+[(x,dodge) for x in dod]
        for sp,cd,mx in((119582,16.,2),(1241059,72.,1)):
            i,s,df=sim(c[sp],cd,mx,red,c[115399],t0,t1)
            print('   ',nm,sp,'casts',len(c[sp]),'idle at full charges %.0f%%'%(100*i),'casts the rules cannot pay',s,'missing s',[round(v,1) for v in sorted(df)][-6:])
    print('    Celestial Infusion casts not paid, by charge recovery:',{cd:sim(c[1241059],cd,1,[(x,3+(2 if (121253,x) in combo else 0)) for x in c[121253]]+[(x,1.5) for x in c[100780]]+[(x,.5) for x in dod],c[115399],t0,t1)[1] for cd in(28.8,36.,43.2,48.,57.6,72.)})
import sqlite3
for db in('df','dg','dj'):
    q=sqlite3.connect(f'file:{S}/{db}.sqlite?mode=ro',uri=True); spent=collections.Counter(); left=collections.Counter(); per=collections.Counter()
    for g, in q.execute('select guid from bot where class=10').fetchall():
        rows=[(t,f,json.loads(p)) for t,f,p in q.execute("select t,feature,payload from event where guid=? and ((feature='rotation' and type='cast_verified') or (feature='metrics' and type='aura' and payload like '%\"spell\":228563,%')) order by id",(g,))]
        cs=[(t,x['spell']) for t,f,x in rows if f=='rotation']
        for t,f,x in rows:
            if f=='metrics' and x['what']=='remove' and x['spell']==228563:
                n=min(((abs(t-u),s) for u,s in cs if s in(121253,100780) and abs(t-u)<700),default=None); spent[n[1] if n else 'other']+=1
        for _,s in cs: per[s]+=1
    print(db,'Blackout Combo spent by',dict(spent),'casts: Keg Smash',per[121253],'Tiger Palm',per[100780],'Blackout Kick',per[205523])
print('Celestial Infusion with two charges, 72 s each, or one; casts not paid and idle at full charges')
for code in('Rq8vjW6TXLaMwYPA','vR8tTGzc4XkYZJBN','GTX9FJpVA7yBbQYc'):
    o=json.load(open(f'{S}/ref-{code}.json')); c=collections.defaultdict(list)
    for x in o['cs']:
        if x['type']=='cast': c[x['abilityGameID']].append(x['timestamp']/1000)
    red=[(x,3) for x in c[121253]]+[(x,1.5) for x in c[100780]]+[(d['timestamp']/1000,.5) for d in o['dt'] if d.get('hitType') in(0,7)]
    t0,t1=o['meta']['startTime']/1000,o['meta']['endTime']/1000
    # Black Ox Brew grants one charge, not all
    def two(cd,mx,bob=1):
        ev=sorted([(t,0,0) for t in c[1241059]]+[(t,1,s) for t,s in red]+[(t,2,0) for t in c[115399]]); ch=mx; pr=0; last=t0; short=0; idle=0
        for t,k,s in ev:
            if ch>=mx: idle+=t-last; pr=0
            else: pr+=t-last+(s if k==1 else 0)
            last=t
            while ch<mx and pr>=cd: ch+=1; pr-=cd
            if k==2: ch=min(mx,ch+bob)
            if k==0:
                if ch<1: short+=1; ch+=1; pr=0
                ch-=1
        return short,round(100*idle/(t1-t0))
    print(code[:4],{(cd,mx):two(cd,mx) for cd in(72,) for mx in(1,2)})
q=sqlite3.connect(f'file:{S}/dj.sqlite?mode=ro',uri=True); first=collections.Counter(); rate=[]; mins=0; n=0; tot=0
for g, in q.execute('select guid from bot where class=10').fetchall():
    w=[t for t,p in q.execute("select t,payload from event where type='taken' and guid=?",(g,)) if json.loads(p).get('source_entry')==241812]
    cs=[t for t,p in q.execute("select t,payload from event where feature='rotation' and type='cast_verified' and guid=?",(g,)) if json.loads(p)['spell']==1241059]
    s=w[0] if w else 0
    for a,b in zip(w,w[1:]+[9e15]):
        if b-a>25000:
            if a-s>40000:
                n+=1; mins+=(a-s)/6e4
                for t in cs:
                    if s-2000<=t<=a: tot+=1; first[min(3,int((t-s)//30000))]+=1
            s=b
print('dj at The Hoardmonger:',n,'attempts of %.1f min on average, Celestial Infusions'%(mins/n),tot,'by half minute of the attempt (last bin: after 90 s)',sorted(first.items()))
