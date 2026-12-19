import re,collections,sys
stacks=[];cur=None
for line in open(sys.argv[1],errors='replace'):
    if not line.strip():
        if cur is not None: stacks.append(cur); cur=None
        continue
    if not line.startswith((' ','\t')): cur=[]; continue
    p=line.strip().split(None,1); s=p[1] if len(p)>1 else '?'
    s=re.sub(r'\+0x[0-9a-f]+$','',s); s=re.sub(r'\(.*$','',s).strip()
    for _ in range(4): s=re.sub(r'<[^<>]*>','',s)
    if cur is not None: cur.append(s)
N=len(stacks)
mode=sys.argv[2]; t=sys.argv[3]; depth=int(sys.argv[4]) if len(sys.argv)>4 else 1
c=collections.Counter()
for st in stacks:
    for i,f in enumerate(st):
        if t in f:
            if mode=='callers': path=' <- '.join(st[i+1:i+1+depth])
            else: path=' -> '.join(reversed(st[max(0,i-depth):i])) or '(self)'
            c[path]+=1; break
print('###',mode,t,f'{100*sum(c.values())/N:.2f}%')
for k,v in c.most_common(int(sys.argv[5]) if len(sys.argv)>5 else 25): print(f'  {100*v/N:5.2f}% {k}')
