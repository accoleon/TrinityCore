import pickle,glob,math
for f in sorted(glob.glob('/tmp/i1903th/log*.pkl')):
    o=pickle.load(open(f,'rb')); P={g:s[1].split('-')[-1][:5] for g,s in o['players'].items()}
    for nm,(X,Y) in dict(s593=(4249,-5166),p498=(4248,-5170),b480=(4166,-4972),p479=(4348,-5170),p458=(4219,-5088)).items():
        r=sorted((math.hypot(c[5]/100-X,-c[4]/100-Y),round(c[0]+8.8,1),P[c[2]]) for c in o['cast'] if c[2] in P and c[4] is not None and c[0]<230)[:3]
        print(f[-12:-4],nm,[(round(a),b,d) for a,b,d in r])
