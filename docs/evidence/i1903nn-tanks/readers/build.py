from split import *
O=ours(sys.argv[1]+".sqlite")
for o in O: o.pop('P')
pickle.dump(O,open(sys.argv[1]+".pk","wb")); print(len(O),[(o['label'],stack0(o['hits'])) for o in O])
