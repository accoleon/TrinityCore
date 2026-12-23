"""chosen_diff.py BEFORE AFTER: the decisions of two np_ch.py outputs whose chosen size differs."""
import re,sys
def rd(p):
    o={}
    for l in open(p):
        m=re.search(r'^(\w+ \w+ \d+ \d+) took (\d+) chance ([\d.]+).* chosen (\d+)(.*)$',l)
        if m: o[m[1]]=(int(m[2]),float(m[3]),int(m[4]),m[5].strip())
    return o
a,b=map(rd,sys.argv[1:3])
for k in a:
    if a[k][2]!=b[k][2]: print(k,'took',a[k][0],'chance %.2f -> %.2f'%(a[k][1],b[k][1]),'chosen',a[k][2],'->',b[k][2],b[k][3], '<- BELOW A SURVIVED GATHER' if 'survived' in b[k][3] and b[k][2]<min(a[k][0],a[k][2]) else '')
print(len(a),'decisions')
