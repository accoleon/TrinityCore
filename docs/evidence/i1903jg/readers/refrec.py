import json
from refmat import *
r=ref('26582959'); print(r.record.keys())
for p in r.record['pulls']: print({k:(v if not isinstance(v,(list,dict)) or len(str(v))<700 else str(v)[:700]) for k,v in p.items()})
