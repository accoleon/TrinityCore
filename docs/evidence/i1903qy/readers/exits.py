"""exits.py SET...: every wind and member: ticks of 1252825 before the member first stood in a shelter and after, with who moved it (chain gather open, victim, posture)"""
import sys,math,collections as C
sys.path.insert(0,'/tmp/qw/x/r'); import mj
SH=[(4423.1,-5575.2,6.3,5.2),(4402.7,-5531.5,4.1,4.4),(4423.1,-5506.5,9.4,9.2),(4517.7,-5538.7,11.7,9.0),(4499.0,-5533.3,10.4,14.8),(4508.0,-5540.0,9.0,7.5),(4523.4,-5498.2,9.6,9.2),(4533.6,-5515.9,7.1,12.1),(4456.5,-5457.8,8.3,7.3),(4467.9,-5394.1,5.3,4.9),(4488.1,-5344.6,3.6,3.5),(4539.8,-5375.1,16.9,6.5)]
inside=lambda x,y: any(((x-a)/c)**2+((y-b)/d)**2<=1 for a,b,c,d in SH)
tot=C.Counter()
for S in sys.argv[1:]:
  for P in mj.load(f'/tmp/qw/{S}/p'):
    ev=P['ev'];mem=P['mem'];tk=next(g for g in mem if mem[g]=='Blood')
    # winds
    W=[]
    for e in ev:
        x=e[4]
        if e[2]=='shelter' and 'ms_until_calm' in x and x.get('phase') in('warning','wind'):
            a=e[0]+x.get('ms_until_wind',0)/1000;b=e[0]+x['ms_until_calm']/1000
            if b-a>12 and x.get('phase')=='wind': a=b-11.2
            if not W or a>W[-1][1]+5: W.append((b-11.2,b))
    ring=[(e[0],e[1]) for e in ev if e[2]=='damage' and e[3]=='taken' and e[4].get('spell') in(1253043,1252826)]
    chain=[];o=None
    for e in ev:
        if e[2]=='pull' and e[3]=='chain':
            r=e[4].get('result')
            if r=='begin': o=e[0]
            elif r in('gathered','tank_dead','wipe','ending','pack_gone','timeout') and o is not None: chain.append((o,e[0]));o=None
    jail=[];o=None
    for e in ev:
        if e[2]=='pull' and e[3]=='chain':
            r=e[4].get('result')
            if r=='jail_wait': o=o or e[0]
            elif r in('jail_go','gathered','begin') and o: jail.append((o,e[0]));o=None
    for a,b in W:
        for g in mem:
            t=[e for e in ev if e[1]==g and e[2]=='damage' and e[3]=='taken' and e[4].get('spell')==1252825 and a-1<=e[0]<=b+1.5]
            if not t: continue
            pos=[(e[0],e[5],e[6]) for e in ev if e[1]==g and e[5] is not None and a-8<=e[0]<=b+.5]
            arr=next((p[0] for p in pos if inside(p[1],p[2])),None)
            aft=[e for e in t if arr and e[0]>arr+1.5]
            ch=any(x<=t[0][0]<=y for x,y in chain); jl=any(x<=t[-1][0] and y>=t[0][0] for x,y in jail)
            far=C.Counter((round(p[1],1),round(p[2],1)) for p in pos if p[0]>=a and not inside(p[1],p[2])).most_common(1)
            mh=sum(e[4].get('damage',0) for e in t)
            dead=any(e[1]==g and e[2]=='death' and e[3]=='died' and a<=e[0]<=b+2 for e in ev)
            tot[S,P['lv'],mem[g],'after' if aft else 'before']+=len(t)
            tot[S,P['lv'],'ALL','after' if aft else 'before',('chain' if ch else '')+('+jail' if jl else '')]+=len(t)
            if len(t)>=2: print(S,P['s'],P['lv'],f"{a:.0f}-{b:.0f}",mem[g][:4],'ticks',len(t),'after arrival',len(aft),'arr',arr and round(arr-a,1),'chain' if ch else '-','jail' if jl else '-','most at',far,'dmg M',round(mh/1e6,2),'DEAD' if dead else '')
for k,v in sorted(tot.items(),key=str): print(k,v)
