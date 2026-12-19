import re,collections,sys,pickle,os
if os.path.exists('st.pkl'):
    stacks=pickle.load(open('st.pkl','rb'))
else:
    stacks=[];cur=None
    for line in open('script.txt',errors='replace'):
        if not line.strip():
            if cur is not None: stacks.append(cur); cur=None
            continue
        if not line.startswith((' ','\t')): cur=[]; continue
        p=line.strip().split(None,1); s=p[1] if len(p)>1 else '?'
        s=re.sub(r'\+0x[0-9a-f]+$','',s); s=re.sub(r'\(.*$','',s).strip(); s=re.sub(r'<.*>','',s)
        if cur is not None: cur.append(s)
    pickle.dump(stacks,open('st.pkl','wb'))
N=len(stacks)
mode=sys.argv[1]
for t in sys.argv[2:]:
    c=collections.Counter()
    for st in stacks:
        for i,f in enumerate(st):
            if f==t:
                if mode=='kids': c[st[i-1] if i>0 else '(self)']+=1
                else: c[st[i+1] if i+1<len(st) else '(root)']+=1
                break
    print('###',mode,t, f'{100*sum(c.values())/N:.2f}%')
    for k,v in c.most_common(14): print(f'  {100*v/N:5.2f}% {k[:110]}')
