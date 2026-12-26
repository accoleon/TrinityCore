import pickle,sys
for f in sys.argv[1:]:
    d=pickle.load(open(f,'rb')); n=[x for x in d['cr'].values() if x['name']=='Loa Speaker Nanea']
    if not n: continue
    s,e=n[0]['first'],n[0]['last']; o=[]
    for t,mm,ff,y,p in d['rows']:
        if y=='burst_window' and s-1<=t<=e: o.append(f"{t-s:.0f}:{p['window']}:{p['result']}:{p['pack']}:{p['at_tank']}/{p['most']}:stood {p['stood_ms']/1000:.0f}")
    pre=[x for x in d['cr'].values() if x['first']<s and not x['name'].endswith('Totem')]
    print(d['name'][-3:],f"{e-s:.0f} s, pack's end {max(x['dead'] or x['last'] for x in pre)-s:.0f}",' | '.join(o))
