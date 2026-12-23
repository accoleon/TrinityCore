import pickle,sys
d,k,a,b=sys.argv[1:5]; P=pickle.load(open(f"s_{d}_{k}.pkl","rb")); L={}
for t,g,f,y,p,x,z in P['ev']:
    if float(a)<=t<=float(b) and g in P['mem'] and x: L.setdefault(int(t),{})[P['mem'][g][:4]]=(round(x),round(z))
for t in sorted(L): print(t,L[t])
