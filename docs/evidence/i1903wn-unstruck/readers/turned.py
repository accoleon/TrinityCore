"""turned.py FILE.sqlite...: ours, first two gathers: times a creature that attacks the tank and carries no blow of the tank turns on another member (samples), with what the member did in the 1.2 s before (its damage on the creature, a heal), how many
turned within 1 s, seconds until the tank's first blow, whether the pull still drew."""
from contact import *
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True);T=C.Counter();N=0;gs=C.Counter();be=[];hp=[];ph=C.Counter();who=C.Counter();sp_=C.Counter()
    for K in keys(f):
        if pathlib.Path(f).stem=='wm' and K['label'].split()[1][0] in 'rv': continue
        N+=2;hi=end2(K);F,A=first(K);tk=tankof(K);H=heals(K);S=K['start'];M=K['members'];pn={i:g for g in M for i,(e,n) in K['unit'].items() if n==M[g][0]};last={};ev=[]
        P=[(t,d.get('result')) for t,g,ft,ty,d in K['ev'] if ft=='pull' and ty=='chain']
        D=C.defaultdict(list)
        for t,g,u,e,sp,am in K['dealt']: D[u,g].append((t,sp))
        for t,u,tg in c.execute('select t,unit,target from creature_sample where run_id=? and instance_id=? and t between ? and ? order by t',(K['run'],K['instance'],S,S+hi*1000)):
            t=(t-S)/1000;v=pn.get(tg)
            if v and v!=tk and last.get(u) not in(None,v) and t<F.get(u,9e9) and K['unit'][u][0]: ev.append((t,u,v,last[u]))
            if v: last[u]=v
        for t,u,v,w in ev:
            r=M[v][2];d=[x for x in D.get((u,v),()) if t-1.3<=x[0]<=t+.1];h=[x for x in H if t-1.3<=x[0]<=t and x[3]>0] if r=='healer' else []
            why='damage' if d else 'heal' if h else 'other';T[r+' '+why+('' if w==tk else ' from a member')]+=1
            if d: sp_[(r,nm(K,d[-1][1]))]+=1
            elif h: sp_[(r,'heal '+nm(K,max(h,key=lambda x:x[3])[1]))]+=1
            be.append(F.get(u,t+99)-t);gs[min(5,sum(t-1<=x[0]<=t+1 and x[2]==v for x in ev))]+=1
            z=[x[1] for x in P if x[0]<=t];ph[next((x for x in reversed(z) if x in('walk','target','draw','collapse_begin','stand','collapsed','gathered','begin','loaded')),None)]+=1
    print(f"{pathlib.Path(f).stem}: a gather {sum(T.values())/N:.2f}: "+', '.join(f'{k} {v/N:.2f}' for k,v in T.most_common())+f" | tank's blow after {q(be):.1f} p90 {q(be,.9):.1f} s | turned together: "+', '.join(f'{k}: {v/N:.2f}' for k,v in sorted(gs.items()))+' | last pull row: '+', '.join(f'{k} {v}' for k,v in ph.most_common())+' | '+', '.join(f'{k} {v/N:.2f}' for k,v in sp_.most_common(12)))
