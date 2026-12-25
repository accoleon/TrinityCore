from split import *
import sys
O=ours("/tmp/ng/nd.sqlite") if not os.path.exists("/tmp/ng/ours.pk") else None
if O:
    for o in O: o.pop('P')
    pickle.dump(O,open("/tmp/ng/ours.pk","wb"))
