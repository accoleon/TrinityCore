import sys,re,collections,subprocess,pickle
# fold 'perf script -F ip,sym' style text into leaf-first tuples -> counts
def short(s):
    s=s.replace('(anonymous namespace)::','').replace('operator()','call'); s=re.sub(r'\+0x[0-9a-f]+$','',s)
    out='';d=0
    for ch in s:
        if ch=='<':d+=1
        elif ch=='>' and d:d-=1
        elif d==0: out+=ch
    lam=''.join(re.findall(r'\$_\d+|\{lambda[^}]*\}',s)[:1])
    i=out.find('(')
    base=out[:i] if i>0 else out
    return base.split(' ')[-1]+(('::'+lam[:8]) if lam and lam[:3] not in base else '')
c=collections.Counter();st=[]
for l in sys.stdin:
    if l[0] in ' \t' and l.strip():
        p=l.split(None,1)
        if len(p)==2: st.append(sys.intern(short(p[1].strip())))
    elif not l.strip():
        if st: c[tuple(st)]+=1
        st=[]
if st:c[tuple(st)]+=1
pickle.dump(c,open(sys.argv[1],'wb'));print(sum(c.values()),len(c))
