from split import *
O=ours("/tmp/ng/new.sqlite")
for o in O: o.pop('P')
pickle.dump(O,open("/tmp/ng/new.pk","wb")); print(len(O),[o['label'] for o in O])
