import pickle,sys,re
P=pickle.load(open('/tmp/prey-sp.pkl','rb'))
a=sys.argv[1:]
if a[0]=='-g':
    for s in sorted(P):
        if re.search(a[1],P[s],re.I) and (len(a)<4 or int(a[2])<=s<=int(a[3])): print(P[s])
else:
    for s in a:
        if '-' in s:
            x,y=map(int,s.split('-'))
            for k in sorted(P):
                if x<=k<=y: print(P[k])
        else: print(P.get(int(s)))
