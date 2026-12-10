import re,sys
def parse(f):
    d={};cur=None
    for l in open(f):
        m=re.match(r'^(\w+) \(guid \d+\): (\d+) dps',l)
        if m: cur=m.group(1); d[cur]={'dps':int(m.group(2)),'rows':[],'casts':{},'gates':'','refused':''}; continue
        if not cur: continue
        m=re.match(r'^\s+(\d+)\s+(\d+)\s+([\d.]+)\s+(\d+)\s+(\d+)$',l)
        if m: d[cur]['rows'].append((m.group(1),float(m.group(3)),int(m.group(4)),int(m.group(5)))); d[cur]['casts'][m.group(1)]=int(m.group(5))
        if 'casts without own damage' in l:
            for s,n in re.findall(r'(\d+)x(\d+)',l): d[cur]['casts'][s]=int(n)
        if 'not_cast gates' in l: d[cur]['gates']=l.split(':',1)[1].strip()
        if 'refused:' in l: d[cur]['refused']=l.split(':',1)[1].strip()
    return d
b=parse(sys.argv[1]); a=parse(sys.argv[2])
for bot in a:
    for tag,d in (('before',b),('after',a)):
        if bot not in d: print(f'{bot:9s} {tag:6s} (no window)'); continue
        x=d[bot]; top=', '.join(f'{s} {p:.1f}%' for s,p,h,c in x['rows'][:5])
        keys=['5308','446035','184367','205180','1257052','113656','100784','100780','117014','188196']
        cs=' '.join(f'{k}:{x["casts"][k]}' for k in keys if k in x['casts'])
        print(f'{bot:9s} {tag:6s} dps {x["dps"]:6d} | top5 {top} | casts {cs} | gates [{x["gates"]}] | refused [{x["refused"]}]')
