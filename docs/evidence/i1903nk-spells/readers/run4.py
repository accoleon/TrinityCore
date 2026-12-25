from split import *
O=ours("/tmp/ng/nk.sqlite")
for o in O: o.pop('P')
pickle.dump(O,open("/tmp/ng/nk.pk","wb")); print(len(O),[(o['label'],sorted(o['members'].values())) for o in O])
