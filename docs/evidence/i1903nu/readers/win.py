import pickle,sys,json
P=pickle.load(open('hoard.pkl','rb'))
enc,a,b,who=int(sys.argv[1]),float(sys.argv[2]),float(sys.argv[3]),sys.argv[4]
skip=set((sys.argv[5] if len(sys.argv)>5 else 'projection').split(','))
x=[p for p in P if p['id']==enc][0]; nm={g:n for g,n,_ in x['pl']}
for t,g,f,ty,d,px,py in x['ev']:
    r=(t-x['o'])/1000
    if a<=r<=b and nm.get(g,'').startswith(who) and ty not in skip and f not in skip:
        print(f"{r:7.2f} ({px or 0:.0f},{py or 0:.0f}) {f}.{ty} {json.dumps(d)[:int(sys.argv[6]) if len(sys.argv)>6 else 330]}")
