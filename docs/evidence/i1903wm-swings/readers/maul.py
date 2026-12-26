"""maul.py JSON...: every Echoing Maul hit on a Holy Paladin with whether her Sacrifice (6940) stood on somebody, its share, and every double loss; how often Paladins hold Sacrifice as a Maul lands."""
import sys,json
for f in sys.argv[1:]:
    K=json.load(open(f)); P=[int(p) for p,(s,r) in K['players'].items() if s=='Paladin-Holy']
    if K['side']!='log' or not P: continue
    p=P[0]; sac=[]; op=None
    for t,ty,a,b,sp in K['buffs']:
        if sp==6940 and a==p:
            if ty=='applybuff': op=(t,K['players'].get(str(b),['?'])[0])
            elif ty=='removebuff' and op: sac.append((op[0],t,op[1])); op=None
    lands=sorted({round(h[0]) for h in K['hits'] if h[3]==1242887}); me=[(h[0],h[5]/(h[8] or 1)) for h in K['hits'] if h[3]==1242887 and h[4]==p]
    nal=[h[0] for h in K['hits'] if h[1]==246404]; n0,n1=min(nal),max(nal)
    print(K['key'],K['level'],'mauls',len(lands),'on her',len(me),'worst share',round(max([x for _,x in me],default=0),2),'Sacrifice in the boss fight',[(round(a-n0),round(b-n0),w) for a,b,w in sac if n0<=a<=n1],'standing as one lands on her',[(round(t-n0),w) for t,_ in me for a,b,w in sac if a<=t<=b+.1],'standing as any lands',[(round(t-n0),w) for t in lands for a,b,w in sac if a<=t<=b+.1])
