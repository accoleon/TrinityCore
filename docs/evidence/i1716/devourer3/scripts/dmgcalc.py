import re,sys,statistics as st
by={}
for l in open(sys.argv[1],errors='replace'):
    if 'DmgDone' not in l or 'owner '+sys.argv[2]+' ' not in l: continue
    m=re.search(r'spell (\d+) eff (\d+) type (\d+).*?pctDone ([\d.]+) pre (\d+) post (\d+) spellmodMul ([\d.]+) mods\[(.*)\]',l)
    if not m: continue
    sp,eff,ty,pd,pre,post,mul,mods=m.groups()
    form='F' if '1217607:' in mods else '-'
    by.setdefault((int(sp),form),[]).append((float(post),float(pd),float(mul)))
for k,v in sorted(by.items()):
    print(k[0],k[1],len(v),round(st.mean(x[0] for x in v)),'pctDone',round(st.mean(x[1] for x in v),3),'modMul',round(st.mean(x[2] for x in v),3))
