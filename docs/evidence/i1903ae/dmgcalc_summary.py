import re,sys,statistics as st,collections as C
pat=re.compile(r'owner (\S+) spell (\d+) eff (\d+) type (\d+) school (\d+) base (\d+) sp (\d+) spcoef (\S+) ap (\d+) apcoef (\S+) flat (\d+) pctDone (\S+) pre (\d+) post (\d+) spellmodMul (\S+) mods\[(.*?)\]')
g=C.defaultdict(list)
for l in open(sys.argv[1]):
    m=pat.search(l)
    if not m: continue
    o,s,e,t,sc,b,sp,spc,ap,apc,fl,pd,pre,post,sm,mods=m.groups()
    g[(o[:-1],int(s),int(e),int(t))].append((int(b),float(spc),int(ap),float(apc),int(fl),float(pd),int(pre),int(post),float(sm),mods))
want=set(int(x) for x in sys.argv[2].split(',')) if len(sys.argv)>2 else None
for k in sorted(g):
    if want and k[1] not in want: continue
    v=g[k]; med=lambda i: st.median(x[i] for x in v)
    mods=C.Counter(x[9] for x in v).most_common(1)[0][0]
    print(k, 'n',len(v),'base',med(0),'apc',med(3),'ap',med(2),'flat',med(4),'pd',round(med(5),3),'pre',med(6),'post',med(7),'sm',med(8),'mods',mods)
