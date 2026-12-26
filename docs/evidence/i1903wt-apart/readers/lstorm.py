import pickle,glob,collections as C,json
L=json.load(open('logs/logs.json'))
for p in sorted(glob.glob('logs/log-*.pkl')):
    S=pickle.load(open(p,'rb'));n=S['names'];H={k for k,v in n.items() if 'Harsh Win' in str(v)}
    t=sorted((r[0],r[1],r[4]) for r in S['taken'] if r[4] in H);cl=[]
    for x in t:
        if not cl or x[0]-cl[-1][-1]>8: cl.append([x[0],x[0]])
        cl[-1][-1]=x[0]
    print(p[9:-4],L[p[9:-4]][0] if p[9:-4] in L else '',round(S['from']),round(S['to']),{k:n[k] for k in H},[(round(a,1),round(b,1)) for a,b in cl],{g:round(len(v)/(S['to']-S['from']+20),2) for g,v in list(S['pos'].items()) if g in S['members']})
