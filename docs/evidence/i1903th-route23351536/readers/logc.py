import pickle,sys,re
o=pickle.load(open(f'log{sys.argv[1]}.pkl','rb'))
P={g:s[1].split('-')[-1][:5] for g,s in o['players'].items()}
ab=o['ab'];n=lambda i:(ab.get(i) if not isinstance(ab.get(i),dict) else ab[i].get('name')) or str(i)
for c in o['cast']:
    nm=str(n(c[3]))
    if c[2] in P and re.search(sys.argv[2],nm): print(f"{c[0]:6.1f} {P[c[2]]} {c[1]} {nm} {c[3]} ({(c[4] or 0)/100:.0f},{(c[5] or 0)/100:.0f})")
