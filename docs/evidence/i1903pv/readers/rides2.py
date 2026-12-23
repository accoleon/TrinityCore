import json,collections as C,sys
sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__))); import rides
D=rides.D; DASH={2983,1850,48265,190784,106898,77761,77764,58875,6544,52174,195072,36554,116841,781,1953,212653,358267,186257,109132,115008,100,252216,102401,102383,102417,102416,198793,189110,111400,192063,192077,444347,49576,370665,73325,212552,232893,344862,355525,1234796,221883,221885,221886,221887,254471,254472,254473,254474,276111,276112,453804,6360,79206,119085,195457,185438,119996,1784,109215,118922}
def wins(run,R):
    PL={int(k):v for k,v in R['players'].items()}; rides.PL=PL; T=rides.track(R); cast=C.defaultdict(list); out=[]
    for e in R['Casts']:
        if e.get('sourceID') in PL and e['type']=='cast': cast[e['sourceID']].append((round((e['timestamp']-R['start'])/1000,2),e['abilityGameID']))
    allc=sorted(t for v in cast.values() for t,_ in v)
    for a,v in T.items():
        q=[v[0]]
        for p in v[1:]:
            if p[0]-q[-1][0]>=1.5: q.append(p)
        i=0
        while i<len(q)-1:
            j=i; yd=0
            while j<len(q)-1:
                dt=q[j+1][0]-q[j][0]; s=((q[j+1][1]-q[j][1])**2+(q[j+1][2]-q[j][2])**2)**.5
                if 12.2<=s/dt<=16.5: yd+=s; j+=1
                else: break
            if j>i and yd>=50 and q[j][0]-q[i][0]>=3.5:
                t0,t1=q[i][0],q[j][0]; near=[c for t,c in cast[a] if t0-10<=t<t1-.1]; dash=[c for c in near if c in DASH]
                form=783 in [c for t,c in cast[a] if t0-60<=t<=t1] and R['players'][str(a)][0].startswith('Druid')
                # dwell of the party: seconds since the player's own last cast before the ride
                last=max([t for t,c in cast[a] if t<=t0] or [0]); nxt=min([t for t,c in cast[a] if t>=t1-.5] or [t1])
                during=[c for t,c in cast[a] if t0+.3<t<t1-.7]
                out.append(dict(run=run,lvl=R['level'],who=PL[a][0],role=PL[a][1],a=a,t0=t0,t1=t1,yd=yd,v=yd/(t1-t0),p0=q[i][1:],p1=q[j][1:],dash=dash,form=form,during=during,last=last,nxt=nxt)); i=j
            else: i+=1
    return out,T,cast,PL
if __name__=='__main__':
    A=[]
    for run,R in D.items(): A+=wins(run,R)[0]
    ride=[r for r in A if not r['dash'] and not r['form'] and not r['during']]
    form=[r for r in A if r['form'] and not r['dash']]
    print('fast windows',len(A),'| with a dash ability',sum(bool(r['dash']) for r in A),'| druid form',len(form),'| ride',len(ride))
    for r in ride: print(r['run'],'+%d'%r['lvl'],r['who'],r['role'],'%.0f-%.0f'%(r['t0'],r['t1']),'%.0fyd %.1f'%(r['yd'],r['v']),'(%.0f,%.0f)->(%.0f,%.0f)'%(r['p0']+r['p1']),'last cast -%.1f next +%.1f'%(r['t0']-r['last'],r['nxt']-r['t1']))
    print(C.Counter(r['role'] for r in ride),len({r['run'] for r in ride}),'runs')
