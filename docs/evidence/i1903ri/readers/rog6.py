import sys, bisect, importlib.machinery, importlib.util, collections as C, statistics as st
from pathlib import Path
R=Path('/home/accoleon/wowmidnight'); sys.path[:0]=[str(R/'tools/lib'),str(R/'dev-tools/wowdb2')]
l=importlib.machinery.SourceFileLoader('mpc',str(R/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); m=importlib.util.module_from_spec(s); l.exec_module(m)
c=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs')
CLONE=(1269205,1269209,1269336,1269340,1269560,1269565,282449)
def run(rid,windows):
    r=m.resolve_ref(rid,c); pl=r.players(); act,names=r.master(); p=next((i for i,q in pl.items() if 'Subtlety' in q['spec']),None)
    if p is None: return
    T=C.Counter();gap={True:C.Counter(),False:C.Counter()};post=[0,0];takes=0;swn={True:0,False:0};gn={True:0,False:0}; byclone=[0,0]
    for w0,w1 in windows:
        ev=sorted((e for e in r.events('Buffs','Friendlies',w0,w1) if e.get('targetID')==p) if w0 is not None else (e for e in r.events('Buffs') if e.get('targetID')==p),key=lambda e:e['timestamp'])
        dm=[e for e in m.ref_damage_events(r,w0 or 0,w1 or 1e9) if e.get('sourceID')==p]
        sd=[];a=None
        for e in ev:
            if e['abilityGameID']==185422:
                if e['type']=='applybuff': a=e['timestamp']
                elif e['type']=='removebuff' and a: sd.append((a,e['timestamp'])); a=None
        ins=lambda t: any(x<=t<=y for x,y in sd)
        G=[];D=[];cur=None
        for e in ev:
            if e['abilityGameID']!=196911: continue
            new={'applybuff':1,'removebuff':0}.get(e['type'],e.get('stack',cur))
            if cur is not None and new>cur: G.append((e['timestamp'],new-cur))
            if cur is not None and new<cur: D.append((e['timestamp'],cur-new))
            cur=new
        used=set()
        for t,d in D:
            takes+=1
            k=next((i for i,(g,q) in enumerate(G) if 60<=g-t<=160 and q==1 and i not in used),None)
            post[1]+=1
            if k is not None: used.add(k); post[0]+=1
        ct=sorted(e['timestamp'] for e in dm if e['abilityGameID'] in CLONE); cts=[]
        for t in ct:
            if not cts or t-cts[-1]>40: cts.append(t)
        for t in cts:
            k=next((i for i,(g,q) in enumerate(G) if 5<=g-t<=70 and i not in used),None); byclone[1]+=1
            if k is not None: used.add(k); byclone[0]+=1
        sw=sorted(e['timestamp'] for e in dm if e['abilityGameID']==1 and e.get('hitType')!=0); rest=[g for i,(g,q) in enumerate(G) if i not in used]
        n=0; j=0; last=None
        E=sorted([(t,0) for t in sw]+[(t,1) for t in rest])
        for t,k in E:
            if last and t-last>2500: n=-99
            last=t
            if k==0: n+=1; swn[ins(t)]+=1
            else:
                gn[ins(t)]+=1
                if n>0: gap[ins(t)][n]+=1
                n=0
    print(rid,'takes',post,'clone',byclone,'swings/gain',{('dance' if k else 'none'):round(swn[k]/max(1,gn[k]),2) for k in swn}, 'gap dance',sorted(gap[True].items())[:9],'gap none',sorted(gap[False].items())[:9])

for w in ((843.5,1043),(1290.2,1482)):
    try: run('22980036',[w])
    except BaseException as e: print('ERR',e)
