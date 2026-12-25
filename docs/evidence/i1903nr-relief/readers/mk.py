import re,sys
L=open(sys.argv[1]).read().split('\n')
# a block runs from its "# stage-library from-report" header to the next
starts=[i for i,l in enumerate(L) if l.startswith('# stage-library from-report')]+[len(L)]
B={}
for a,b in zip(starts,starts[1:]):
    t='\n'.join(L[a:b]).rstrip()+'\n'; m=re.search(r'mplus-ref run (\d+)',t); r=m.group(1) if m else None
    t=re.search(r'^.*?^  keystone_route [^\n]*\n',t,re.S|re.M).group(0)
    n=re.search(r'^party (.*)$',t,re.M).group(1).split(',')
    print(r,n[0][-2:],len(t.split('\n')),file=sys.stderr)
    B.setdefault(r,(t,[x.strip() for x in n]))
want=[('24460440',5),('23351536',4),('23320902',3),('24953478',3),('27677950',3)]
order=[]; left=dict(want)
while any(left.values()):
    for r,_ in want:
        if left[r]: order.append(r); left[r]-=1
out=[]
for i,r in enumerate(order):
    t,n=B[r]; s='a'+chr(97+i)
    for x in n: t=re.sub(r'\b%s\b'%re.escape(x),x[:-2]+s,t)
    assert not re.search(r'\b\w+%s\b'%n[0][-2:],'\n'.join(l for l in t.split('\n') if l.startswith(('bot ','party')))) or n[0][-2:]==s
    out.append(t)
open(sys.argv[2],'w').write('\n'.join(out)); print(order)
