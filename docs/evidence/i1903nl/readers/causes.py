"""causes.py PICKLES...: every gather of the route a key played: what it held, what the first decision took, and why the rest came later; the cost: creature-seconds those creatures fought outside it.
For the creatures of one decision: the seconds each fought unstruck while another of them was struck, by where it was."""
import sys, re, json, collections as C, bisect
import mj
G='/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide'; chain={}; way=C.defaultdict(dict); into=C.defaultdict(set)
for l in open(G):
    if m:=re.match(r'pull (\d+)( of blood)? spawn ([\d,]+)',l): chain[int(m[1])]=([int(x) for x in m[3].split(',')],bool(m[2]))
    if m:=re.match(r'route (keystone(?:/blood)?) (\d+) spawn ([\d,]+)( into)?',l):
        for s in m[3].split(','): way[m[1]][int(s)]=int(m[2]); 
        if m[4]: into[m[1]].add(int(m[2]))
def reason(w):
    if w.startswith('chance'): return 'projection: '+{'tank':'the tank','healer':'the healer','damage':'a dealer'}[w.rsplit('_',1)[1]]
    return {'overlap_size':'more than 11 creatures with the fight before','behind':'behind'}.get(w,w)
def run(ps):
    tot=C.Counter(); num=C.Counter(); un=C.Counter(); out=[]
    for d in ps:
        for P in mj.load(d):
            rt='keystone' if P['s'][0]=='c' else 'keystone/blood'; W=way[rt]; E={}; K={}; hit=C.defaultdict(list); dec=C.defaultdict(list); pos={}; lv=P['lv']; key=lv if d[-2:]!='xx' else 0
            for t,g,f,y,p,x,z in P['ev']:
                if t>2500: break
                if f=='pull' and y=='engaged' and p.get('spawn_id') and p['guid'] not in E: E[p['guid']]=(t,p['spawn_id'])
                if f=='damage' and y=='done' and p.get('target_entry'):
                    hit[p['target_guid']].append(t)
                    if p.get('killed'): K[p['target_guid']]=t
                if f=='pull' and y=='capacity' and p['result']=='decide': dec[p['chain']].append((t,p))
            by={s:(t,K.get(u),u) for u,(t,s) in E.items()}
            for c,D in sorted(dec.items()):
                if c not in chain: continue
                sp=[s for s in chain[c][0] if s in W and W[s] not in into[rt]]; t0,p0=D[0]; took={int(x.split('.')[0]) for x in p0['route_pulls'].split(',') }
                parts={x for x in p0['route_pulls'].split(',')}; why={}; fail=None
                for w in p0['refused'].split():
                    a,e,r=w.split(':')
                    if r!='behind': fail=fail or r
                    why.setdefault(int(a.split('.')[0]),r)
                if 'spikes' in p0['candidates'].split()[-1]: fail='spikes'
                n1=0; lost=C.Counter()
                for s in sp:
                    if s not in by: lost['never fought']+=0; num['never fought']+=1; continue
                    a,k,u=by[s]; k=k or a
                    if W[s] in why and W[s] not in took:
                        r='party spikes meet' if fail=='spikes' else reason(fail or 'behind'); r=(r+' (with creatures of the fight before)') if r.startswith('proj') and p0['beside'] else r
                        lost[r]+=k-a; num[r]+=1
                    elif a<t0-3: lost['fought before the gather was asked for']+=k-a; num['fought before the gather was asked for']+=1
                    else: n1+=1
                tot.update({(lv,r):v for r,v in lost.items()})
                out.append(f"{d[-2:]} {P['s']} +{lv} {t0:5.0f} s chain {c}: reference {len(sp)}, first decision {n1} beside {p0['beside']}, chance {p0['proj_death_chance']:.2f} | "+'; '.join(f'{r} {v:.0f}' for r,v in lost.items() if v))
                # struck together: the creatures of each decision
                for q,(t,p) in enumerate(D):
                    names={int(x.split('.')[0]) for x in p['route_pulls'].split(',')}; end=D[q+1][0] if q+1<len(D) else 1e9
                    U=[by[s] for s in sp if s in by and W[s] in names and t-3<=by[s][0]<end]
                    if len(U)<2: continue
                    first=min(u[0] for u in U); last=max(u[1] or u[0] for u in U); H={u[2]:sorted(hit[u[2]]) for u in U}; stand=None
                    for sec in range(int(first),int(last)):
                        st={u[2] for u in U if (i:=bisect.bisect_left(H[u[2]],sec-2))<len(H[u[2]]) and H[u[2]][i]<sec+1}
                        if not st: continue
                        for a,k,u in U:
                            if u in st: tot[lv,'struck']+=1; continue
                            if a>sec: un[lv,'not drawn yet']+=1
                            elif k and k<=sec: un[lv,'dead already']+=1
                            else: un[lv,'in the fight, not struck']+=1
    return tot,num,un,out
if __name__=='__main__':
    tot,num,un,out=run(sys.argv[1:]); print('\n'.join(out)); print('\ncreature-seconds fought outside the first decision, by its reason')
    for (lv,r),v in sorted(tot.items(),key=lambda x:(x[0][0],-x[1])): print(f'+{lv} {r}: {v:.0f}')
    print('\nwithin a decision, creature-seconds while another of its creatures is struck'); [print(f'+{lv} {r}: {v}') for (lv,r),v in sorted(un.items())]
