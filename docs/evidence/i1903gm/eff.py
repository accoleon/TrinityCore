import lib,collections,json,statistics as st,bisect,math,pickle,sys
OUT=[]
for s in lib.PARTIES:
    P=lib.Party(s);R=P.role
    pos=collections.defaultdict(list)
    for a,g,k,x,y,q in P.ev:
        if g and x is not None: pos[g].append((a,x,y))
    def at(g,t):
        v=pos[g];i=bisect.bisect_right(v,t,key=lambda z:z[0])-1
        return v[i][1:] if i>=0 else None
    E={}
    dmg=collections.defaultdict(list)
    for a,g,k,x,y,q in P.ev:
        if k=='timeline/enemy_cast_begin' and q['spell']==1238801:
            e=E.setdefault(q['caster_guid'],dict(b=[],f=[],xy=(q['caster_x'],q['caster_y']),ord=collections.defaultdict(list),dm=[],kill=None)); e['b'].append(a); e['xy']=(q['caster_x'],q['caster_y'])
        elif k=='timeline/enemy_cast' and q['spell']==1238801 and q.get('caster_guid') in E: E[q['caster_guid']]['f'].append((a,q.get('result') or q.get('outcome')))
        elif k=='controller/order' and q.get('target_entry')==245567:
            E.setdefault(q['target_guid'],dict(b=[],f=[],xy=None,ord=collections.defaultdict(list),dm=[],kill=None))['ord'][R.get(g)].append((a,q['state'],q['reason']))
        elif k=='damage/done' and g:
            if q['target_entry']==245567:
                c=int(q['target_guid'].split('-')[-1],16); e=E.get(c)
                if e is None: e=E[c]=dict(b=[],f=[],xy=None,ord=collections.defaultdict(list),dm=[],kill=None)
                e['dm'].append((a,R[g],q['amount'] or 0,q.get('target_hp')))
                if q['killed']: e['kill']=a
            dmg[g].append((a,q['target_entry'],q['amount'] or 0,int(q['target_guid'].split('-')[-1],16)))
    for c,e in E.items():
        ts=e['b']+[d[0] for d in e['dm']]
        if not ts: continue
        t0=min([e['b'][0]-2.0] if e['b'] else [min(ts)]);t0=min(t0,min(ts)); end=e['kill'] or max(ts)
        if not 0<t0<P.hoard: continue
        n=0
        for b in e['b']:
            if end>=b+5.95: n+=1
        OUT.append((s,c,t0,end,e,n))
        e['tank']=[]; 
        if e['xy']:
            for t in range(int(t0),int(end)+1):
                row={}
                for g,r in R.items():
                    p=at(g,t); row[r]=(math.dist(p,e['xy']) if p and P.alive(g,t) else None)
                tg={}
                for g,r in R.items():
                    v=dmg[g];i=bisect.bisect_left(v,t,key=lambda z:z[0]);cc=collections.Counter()
                    while i<len(v) and v[i][0]<t+1: cc[v[i][1]]+=v[i][2];i+=1
                    tg[r]=cc.most_common(1)[0][0] if cc else None
                od=[r for r,o in e['ord'].items() if [z for z in o if z[0]<=t] and [z for z in o if z[0]<=t][-1][1] in('issued','accepted','fired')]
                e['tank'].append((t,row,tg,od))
pickle.dump(OUT,open('eff.pkl','wb'))
multi=[o for o in OUT if o[5]>=2]
print('effigies',len(OUT),'finished casts',sum(o[5] for o in OUT),'with>=2',len(multi),'their casts',sum(o[5] for o in multi))
print(collections.Counter(min(o[5],9) for o in OUT))
for s,c,t0,end,e,n in multi:
    fd=min(e['dm'])[0] if e['dm'] else None
    fo=min([o[0][0] for o in e['ord'].values()] or [None],key=lambda z:z or 0)
    rows=e['tank'];m=len(rows)
    f=lambda r:[x[1][r] for x in rows if x[1].get(r) is not None]
    md=lambda r:(f"{st.median(f(r)):.0f}" if f(r) else 'dead')
    alive=st.mean(sum(v is not None for v in x[1].values()) for x in rows) if rows else 0
    oc=sum(1 for x in rows if x[3]);
    ref=collections.Counter(z[2] for o in e['ord'].values() for z in o if z[1]=='refused')
    tg=collections.Counter(v for x in rows for r,v in x[2].items() if r!='Tank' and v)
    print(f"{s} {c} t{t0:.0f} life {end-t0:.0f}{'' if e['kill'] else '*'} fin {n} | firstdmg {'-' if fd is None else round(fd-t0,1)} order {'-' if fo is None else round(fo-t0,1)} ordered-s {oc}/{m} | yd T{md('Tank')} F{md('Feral')} A{md('Arms')} O{md('Outlaw')} H{md('Resto')} alive {alive:.1f} | dmg {sum(d[2] for d in e['dm'])/1e6:.1f}M | ref {dict(ref)} | tg {tg.most_common(4)}")
