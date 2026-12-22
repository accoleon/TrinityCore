"""feasts.py TAG..: per Feast of Misery (cast begun), before The Hoardmonger's first swing: ticks a member, lost a tick, start health, other damage, bleeds, effigy; logs with 'logs'."""
import sys,statistics as S; from norm import *
F,Z,EF,SP=1238725,1238439,245567,245855
def hoard(r):
    t=[x[0] for x in r['T'] if x[2]==241812]; return min(t) if t else 1e9
def feasts(r):
    out=[];H=hoard(r); m=[p for p in r['role']]
    fc=[b for b in r['B'] if b[3]==1238687]
    for t,e,u,s,_ in fc:
        if t>H: continue
        tk=[x for x in r['T'] if x[4]==F and x[3]==u and t+1<x[0]<t+7.6]
        if not tk: out.append(dict(t=t,u=u,none=True)); continue
        ov=[b for b in fc if b[2]!=u and abs(b[0]-t)<5]
        efs={k:v for k,v in r['don'].items() if k[0]==EF}
        sp=[k for k,v in r['don'].items() if k[0]==SP and any(abs(x[0]-t)<8 for x in v)]
        o=dict(t=t,u=u,ov=len(ov),mem={},sp=len(sp),eng=len({k for k,v in r['don'].items() if any(abs(x[0]-t)<4 for x in v)}))
        dead={d[1] for d in r['D'] if t-20<d[0]<=t}
        for p in m:
            if p in dead: continue
            a=[x for x in tk if x[1]==p]; w=[x for x in r['T'] if x[1]==p and t<=x[0]<=t+6.6]
            hpb=[x for x in r['T'] if x[1]==p and x[0]<=t and x[8] is not None and x[0]>t-6]
            mx=max([x[9] or 0 for x in w+hpb] or [0])
            o['mem'][p]=dict(n=len(a),lost=sum(x[5] for x in a),ab=sum(x[6] for x in a),raw=sum(x[7] for x in a),mx=mx,bleed=sum(x[5]+x[6] for x in w if x[4]==Z),mel=sum(x[5]+x[6] for x in w if x[4]==1),oth=sum(x[5]+x[6] for x in w if x[4] not in(1,F,Z) and x[2]>200000),f2=sum(x[5]+x[6] for x in w if x[4]==F and x[3]!=u),died=[d for d in r['D'] if d[1]==p and t<d[0]<=t+7],role=r['role'][p],cls=r['cls'][p],b8=sum(x[5]+x[6] for x in r['T'] if x[1]==p and t-8<=x[0]<t))
        out.append(o)
    return out
if __name__=='__main__':
    q=lambda v,p:sorted(v)[int(p*(len(v)-1))] if v else float('nan')
    for tag in sys.argv[1:]:
        for lvl in ((24,) if tag=='logs' else (24,20)):
            R=[r for r in (logs() if tag=='logs' else ours(tag)) if r['level']==lvl]
            print('==',tag,lvl,'runs',len(R)); A=[];pre=[]
            for r in R:
                f=feasts(r); pre.append(len(f)); A+=[x for x in f if 'mem' in x]
                if tag=='logs': print('  ',r['name'],'hoard',round(hoard(r)),'feasts',[(round(x['t']),x.get('ov'),x.get('sp'),x.get('eng'),max([m['n'] for m in x.get('mem',{}).values()] or [0])) for x in f])
            M=[m for x in A for m in x['mem'].values()]; D=[m for m in M if m['role']!='tank']
            print(' feasts a run',pre,'overlapping share',S.mean(x['ov']>0 for x in A),'creatures being hit',q([x['eng'] for x in A],.25),q([x['eng'] for x in A],.5),q([x['eng'] for x in A],.75))
            print(' ticks a member',C.Counter(m['n'] for m in D).most_common(7),'tank',C.Counter(m['n'] for m in M if m['role']=='tank').most_common(5))
            full=[m for m in D if m['n']>=4 and m['mx']]
            sh=lambda k:' '.join('%.2f'%q([(m[k])/m['mx'] for m in full],p) for p in(.1,.25,.5,.75,.9))+' mean %.2f'%S.mean([m[k]/m['mx'] for m in full])
            print(' non-tank, shares of max health over 6.6 s (10 25 50 75 90 mean); max health',q([m['mx'] for m in full],.1),q([m['mx'] for m in full],.5))
            for k in('raw','lost','ab','f2','bleed','mel','oth','b8'): print('   ',k,sh(k))
            print(' lost+ab per raw',S.median((m['lost']+m['ab'])/m['raw'] for m in full if m['raw']),' died in it',sum(bool(m['died']) for m in D),'of',len(D))
