"""The touches of a settled Echo of Nalorakk per instance and member, from the server log: touches.py SERVER.LOG
One touch deals Spectral Slash 1255577 every 2 s for 12 s, so damage rows count more than touches."""
import re,sys
from collections import Counter
C=Counter(re.findall(r' i(\d+) Echo of Nalorakk .*Spectral Slash 1255577 on (\w+)',open(sys.argv[1],errors='replace').read()))
for (i,n),k in sorted(C.items(),key=lambda x:(int(x[0][0]),x[0][1])): print('instance',i,n,k)
