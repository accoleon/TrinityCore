import sys,pickle,collections as C
P=pickle.load(open(sys.argv[1],'rb')); print(P.keys()); k=list(P)[0]; P=P[k] if 'done' not in P else P
print({a:(len(b) if hasattr(b,'__len__') else b) for a,b in P.items()})
print([x for x in P['enemy'] if x[2]==245567][:6]); print([ (x[0],x[1],x[4]) for x in P['enemy'] if x[2]==245855][:14])
print(P['pack'][:2] if 'pack' in P else 0); print([x for x in P['casts'] if x[1]=='Outlaw'][:6])
print(C.Counter(x[2] for x in P['other']).most_common(60) if 'other' in P else 0)
