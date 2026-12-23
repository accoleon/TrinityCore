import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pd/tree/docs/evidence/i1903nt/readers'); sys.dont_write_bytecode=True
import mj,causes,collections as C,re
T=C.Counter(); N=C.defaultdict(list)
for P in mj.load('/tmp/pk',['aa','ab','ac','ad']):
    _,st=causes.run(P,False); s=P['s']; ev=P['ev']; tk=next(g for g in P['mem'] if P['mem'][g]=='Blood')
    L=[(e[0],e[4]) for e in ev if e[2:4]==('pull','leftover')]
    for a,b,k,why in st:
        w=sum(v for n,v in k.items() if n=='walk')
        if why!='none' or not w: continue
        started=max([e[0] for e in ev if e[2:4]==('pull','pull') and e[4].get('result')=='pulling' and e[0]<a-8] or [0])
        dead=any(e[2]=='death' and e[3]=='died' and a-75<=e[0]<=b for e in ev)
        rows=[(t,d) for t,d in L if t<=a+1]
        # the standing reason: the last refusal of the pull in hand that a later row did not take back
        last=None
        for t,d in rows:
            r=d.get('result')
            if r=='refused' and d['why']!='not_asked': last=(t,d['why'],d.get('beside_yd') or 0,d.get('creatures'))
            elif r in('overlap','joined') : last=(t,'after '+r,0,d.get('creatures'))
        nx=next((e[4] for e in ev if e[2:4]==('pull','pull') and e[4].get('result')=='pulling' and e[0]>=a-8),{})
        gs=[(round(e[0]-a),e[2]+'.'+e[3],e[4].get('result') or e[4].get('step') or '') for e in ev if a-20<=e[0]<=b and e[2] in('gate','passage','boon','guide','offering')]
        r='recovery' if dead else last[1] if last else '-'
        T[re.sub(r'\d+:','',r)]+=w; N[re.sub(r'\d+:','',r)].append(f"{s} {a:.0f} ({w} s, row {a-last[0]:.0f} s before, {last[1]} {last[2]:.0f} yd, {last[3]} living; next {nx.get('name')} {nx.get('target_yd',0):.0f} yd; {gs[:4]})")
for k,v in T.most_common(): print(k,v); print('   '+'\n   '.join(N[k]))
