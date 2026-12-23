import pickle,sys,re
D={'qr':'/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p','qf':'/tmp/qw/qf/p'}
s,k,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4]);rx=re.compile(sys.argv[5]);wd=int(sys.argv[6]) if len(sys.argv)>6 else 260
P=pickle.load(open(f'{D[s]}/{k}.pkl','rb'))
for e in P['ev']:
    if a<=e[0]<=b:
        l=f"{e[2]}.{e[3]} {e[4]}"
        if rx.search(l): print(f"{e[0]:.2f} {P['mem'].get(e[1],'-')[:4]} ({e[5] or 0:.0f},{e[6] or 0:.0f}) {l}"[:wd])
