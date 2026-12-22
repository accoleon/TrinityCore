"""Combat seconds of a run (until every member lies dead) in which the healer reaches or casts nothing, by cause."""
import pickle,json,collections,bisect,math,sys,sec
import t2
ALL=pickle.load(open('sec_ours.pkl','rb')); PP={}
for s in('dd','df','dg','dn'):
    for P in pickle.load(open(f'p_{s}.pkl','rb')): PP[(s,P['run'],P['suf'])]=P
tot=collections.Counter(); reachc=collections.Counter(); idle=collections.Counter(); idlow=collections.Counter(); el=collections.Counter(); comb=0; death=[]; back=[]
low8=lambda r,m:(r['hp'].get(m) or 100)<80
for o in ALL:
    k=(o['set'],o['run'],o['suf']); P=PP[k]; H=collections.defaultdict(list)
    for t,ro,f,ty,pl in P['ev']: H[(ro,f,ty)].append((t,pl))
    clean={r['t']:r for r in t2.clean(o)}
    walks={ro:[(t-json.loads(pl)['walk_s']*1000,t,json.loads(pl)['why']) for t,pl in H[(ro,'encounter','walk')]] for ro in P['mem']}
    haz={ro:[] for ro in P['mem']}
    for ro in haz:
        a=None
        for t,ty,pl in sorted([(t,'c',pl) for t,pl in H[(ro,'owner','claim')]]+[(t,'r',pl) for t,pl in H[(ro,'owner','release')]]):
            d=json.loads(pl)
            if d['owner']!='hazard': continue
            if ty=='c': a=t
            elif a: haz[ro].append((a,t)); a=None
    fol=[(t,json.loads(pl)['state']) for t,pl in H[('healer','follow','follow')]]
    ch=[(t,json.loads(pl)['result']) for t,pl in H[('tank','pull','chain')]]
    def why(ro,t):
        for a,b in haz[ro]:
            if a-500<=t+500<=b+1000: return 'hazard'
        for a,b,w in walks[ro]:
            if a<=t+1000 and t<=b: return w
        return None
    for x in o['dead'].get('healer',()): death.append((k,x[0]))
    for r in o['rows']:
        t=r['t']; comb+=1
        if 'healer' in r['dead']: tot['healer lies dead']+=1; continue
        if t not in clean: tot['healer back from a death, not yet within 40 yd']+=1; continue
        c=clean[t]; D=c['d']; out=[m for m,d in D.items() if d>40]
        i=bisect.bisect_right(ch,(t,'~'))-1; phase=ch[i][1] if i>=0 and t-ch[i][0]<40000 else ''
        gather=phase in('begin','target','draw','party_approach','ring','stand_plan','gathered','regroup','collapse_begin','pack_drawn','walk_back','draw_failed','ring_failed','defer')
        if out:
            tot['a member farther than 40 yd']+=1
            m=max(out,key=lambda m:D[m]); hw=why('healer',t); mw=why(m,t); 
            j=bisect.bisect_right(fol,(t,'~'))-1; fs=fol[j][1] if j>=0 else ''
            q=('gather, the healer follows' if gather else 'healer escapes a hazard' if hw=='hazard' or hw=='hazard_escape' else 'member escapes a hazard' if mw in('hazard','hazard_escape') else 'member chases its enemy' if mw=='chase' else 'healer walks to a spot or its stop' if hw=='move' else 'member walks to a spot' if mw=='move' else 'healer follows' if fs=='following' else 'healer stands, member stands')
            reachc[(q)]+=1; el[q]+=any(low8(c,m) for m in out); 
        I=1-c['busy']
        if I>0:
            hw=why('healer',t); need=any(low8(c,m) for m in D) or low8(c,'healer')
            q='walks: hazard escape' if hw in('hazard','hazard_escape') else 'walks: '+hw if hw else 'walks: other' if (c['v'] or 0)>2 else None
            if not q:
                R=[(json.loads(pl).get('gate')) for u,pl in H[('healer','rotation','cast')] if t-300<=u<t+1000 and '"not_cast"' in pl]
                F=[(json.loads(pl).get('result')) for u,pl in H[('healer','rotation','cast_refused')] if t-300<=u<t+1000]
                q='stands: refused '+str(F[0]) if F else 'stands: gate '+str(R[0]) if R else 'stands: cast bar cancelled' if any('"cancelled"' in pl for u,pl in H[('healer','rotation','cast')] if t-1500<=u<t+1000) else 'stands: no row cast'
            idle[q]+=I; idlow[q]+=I*need
json.dump([(k,t) for k,t in death],open('hdeaths.json','w'))
print('combat s',comb); 
for a,b in tot.most_common(): print(f'{b:6d} {b/comb:.1%} {a}')
print('\na member farther than 40 yd, seconds | of them that member below 80%'); 
for a,b in reachc.most_common(): print(f'{b:5d} {el[a]:4d} {a}')
print('\nidle seconds | with a member below 80%  total',round(sum(idle.values())),round(sum(idlow.values())))
for a,b in idle.most_common(25): print(f'{b:6.0f} {idlow[a]:6.0f} {a}')
print('healer deaths',len(death))
