"""Party run 1 before The Hoardmonger, as ref_a.py reads the references: swings of trash creatures on the four, first hits, and every episode of a creature on a member the tank had not hit: how it was met."""
import lib,collections,statistics as st,bisect,math,pickle
Q=lambda v,p: sorted(v)[int(p*(len(v)-1))] if v else None
EP=[];tot=collections.Counter()
for lv in 'tu':
    lat=[];who=collections.Counter();nev=0;ncre=0;dist=[];sw=0;oth=0;bef=0
    for s in lib.PARTIES:
        if s[0]!=lv: continue
        P=lib.Party(s);R=P.role;tg=P.gid['Tank'];pos=collections.defaultdict(list);F=collections.defaultdict(dict);eng={};S=collections.defaultdict(list);chain=[];err=collections.defaultdict(list)
        for a,g,k,x,y,q in P.ev:
            if g and x is not None: pos[g].append((a,x,y))
            if not 0<a<P.hoard: continue
            if k in('damage/done','damage/white') and g and str(q.get('target_guid','')).startswith(('Creature','Vehicle')): F[q['target_guid']].setdefault(g,(a,q.get('spell')))
            elif k=='damage/taken' and q.get('spell')==0 and str(q['source_guid']).startswith(('Creature','Vehicle')): S[q['source_guid']].append((a,g,q.get('amount') or 0,q.get('source_entry'),q.get('source')))
            elif k=='pull/engaged': eng.setdefault(q['guid'],(a,q['victim'][:4],q.get('in_pack'),q.get('spawn_id')))
            elif k=='pull/chain' and q['result'] not in('target','draw'): chain.append((a,q['result']))
            elif k in('gate/use','boon/use'): err[g].append(a)
        def at(g,t):
            v=pos[g];i=bisect.bisect_right(v,t,key=lambda z:z[0])-1;return v[i][1:] if i>=0 else (1e6,1e6)
        for m,f in F.items():
            e=P.mob.get(m)
            if not e or e[3] in(245567,): continue
            ncre+=1;fg=min(f.items(),key=lambda z:z[1][0]);who[R[fg[0]]]+=1
            if tg in f: lat.append(f[tg][0]-fg[1][0])
            else: nev+=1
        for m,v in S.items():
            last=-99
            for a,g,amt,en,nm in v:
                sw+=1
                if g==tg: continue
                oth+=1;d=math.dist(at(tg,a),at(g,a));dist.append(d);b=not(tg in F[m] and F[m][tg][0]<=a);bef+=b
                if a-last>6:
                    c=[z for z in chain if z[0]<=a];f=F[m];fg=min(f.items(),key=lambda z:z[1][0]) if f else None
                    en_=eng.get(m)
                    EP.append(dict(s=s,a=a,on=R[g],nm=nm,d=d,tank_hit=not b,tank_alive=P.alive(tg,a),eng=(round(a-en_[0],1),en_[1],en_[2],en_[3]) if en_ else None,first=(R[fg[0]],round(fg[1][0]-a,1),fg[1][1]) if fg else None,chain=(c[-1][1],round(a-c[-1][0],1)) if c else None,err=[round(a-z,1) for z in err[g] if 0<a-z<30],n=sum(1 for z in v if z[1]!=tg and a<=z[0]<a+10),md=math.dist(at(g,a),at(tg,a))))
                last=a
    print(f"+{20 if lv=='t' else 24}: creatures {ncre}, swings {sw}, on others {oth} ({oth/sw:.0%}), before the tank hit it {bef}; tank distance median {st.median(dist):.0f}; first hit by {dict(who)}; tank later by median {st.median(lat):.1f} p90 {Q(lat,.9):.1f} s; never hit by the tank {nev}")
A=[e for e in EP if e['tank_alive']]
print('episodes',len(EP),'tank alive',len(A),'tank had hit it',sum(e['tank_hit'] for e in A))
B=[e for e in A if not e['tank_hit']]
def how(e):
    if e['err']: return 'errand return'
    if not e['eng']: return 'no engage row'
    v=lib.ROLE.get(e['eng'][1],'?')
    return f"engaged on {'tank' if v=='Tank' else 'member'} {'>2 s' if e['eng'][0]>2 else '<2 s'} before"
print(collections.Counter(how(e) for e in B)); print('chain phase',collections.Counter(e['chain'][0] if e['chain'] else None for e in B)); print('first hit before the swing',collections.Counter((e['first'][0] if e['first'] and e['first'][1]<=0.05 else 'nobody') for e in B)); print('in pack',collections.Counter(e['eng'][2] if e['eng'] else None for e in B))
for e in B: print(e['s'],round(e['a'],1),e['nm'],'on',e['on'],f"tank {e['d']:.0f} yd",'eng',e['eng'],'first',e['first'],'chain',e['chain'],'err',e['err'],'swings 10 s',e['n'])
