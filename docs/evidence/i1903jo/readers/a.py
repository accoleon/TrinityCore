import sys,pickle; sys.path.insert(0,'rd')
P=pickle.load(open(sys.argv[1],'rb'))['va']
print({(repr(x[5])) for x in P['done'] if x[4]==245567},{repr(x[3]) for x in P['enemy'] if x[2]==245567})
