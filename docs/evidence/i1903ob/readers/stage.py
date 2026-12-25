S=open('/home/accoleon/wowmidnight-runtime/evidence/i1903ny/set.stage').read().split('\n')
blocks={};cur=[];i=0;order=[]
while i<len(S):
    cur.append(S[i])
    if S[i].startswith('party '):
        cur+=S[i+1:i+3]; i+=2
        x=cur[-3].split()[1].split(',')[0][-2:]; r=cur[-1].split()[-1]
        blocks.setdefault(r,(x,cur[-3].split()[1].split(','),cur)); cur=[]
    i+=1
want=[('log-24460440',10),('log-23320902',2),('log-23351536',2),('log-24953478',2),('log-27677950',2)]
sf=['a'+chr(97+i) for i in range(18)]
todo=[r for r,n in want for _ in range(n)]
# interleave so that staging order does not tie to route
out=[]
for x,r in zip(sf,todo):
    ox,names,b=blocks[r]; t='\n'.join(b)
    for n in names: assert n.endswith(ox); t=t.replace(n,n[:-2]+x)
    out.append(t)
open('/home/accoleon/wowmidnight-runtime/evidence/i1903ob/set.stage','w').write('\n\n'.join(out)+'\n')
