from split import *
O=ours("/tmp/ng/nf.sqlite")
for o in O: o.pop('P')
pickle.dump(O,open("/tmp/ng/nf.pk","wb")); print(len(O),[o['label'] for o in O])
