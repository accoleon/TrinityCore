"""Each healer death with the fight going on: dead -> alive again -> within 40 yd of a living member, and what the time went to."""
import pickle,json,collections,bisect,math,sec
ALL=pickle.load(open('sec_ours.pkl','rb')); PP={}
for s in('dd','df','dg','dn'):
    for P in pickle.load(open(f'p_{s}.pkl','rb')): PP[(s,P['run'],P['suf'])]=P
st=lambda L:(sorted(L)[len(L)//2],max(L)) if L else None
res=collections.Counter(); W=[];N=0; fails=collections.Counter(); allm=collections.Counter(); wm=collections.Counter()
for o in ALL:
    k=(o['set'],o['run'],o['suf']); P=PP[k]; rows=[r['t'] for r in o['rows']]
    for t,ro,f,ty,pl in P['ev']:
        if f=='navlink' and ty=='cross':
            d=json.loads(pl)
            if d['result']=='timed_out': fails[(ro,d.get('use_fail','')[:60])]+=1; wm[ro]+=d.get('after_s') or 0
            else: allm[(ro,d['result'],d.get('reason'))]+=1
    for a,b in o['dead'].get('healer',()):
        i=bisect.bisect_left(rows,a); 
        if b>1<<60: res['no second life in the archive']+=1; continue
        f=sum(a<=x<b for x in rows); 
        # back
        e=None
        for r in o['rows']:
            if r['t']>b and r['d'] and min(r['d'].values())<=40: e=r['t']; break
        W.append((k,round((a-P['t0'])/1000),round((b-a)/1000),e and round((e-b)/1000),f,sum(b<=x<(e or 1<<62) for x in rows)))
for w in sorted(W,key=lambda w:-(w[4]+w[5]))[:25]: print(w)
print('deaths',len(W),res,'combat s dead',sum(w[4] for w in W),'on the way',sum(w[5] for w in W))
print('timed out',fails.most_common(20),wm); print(allm.most_common(20))
