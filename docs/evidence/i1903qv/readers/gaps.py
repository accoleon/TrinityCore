import pickle,sys
D=sys.argv[1]
for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D}/{k}.pkl','rb'))
    ts=[e[0] for e in P['ev'] if e[2]=='damage' and e[3] in('done','white')]
    g=[(round(a),round(b-a)) for a,b in zip(ts,ts[1:]) if b-a>6]
    print(k,len(g),'sum',sum(x[1] for x in g),[x for x in g if x[1]>=15])
