import re,sys,collections
# usage: casts.py LOG INSTANCES(comma) -> per instance: spell -> times (first 8) and count
log,insts=sys.argv[1],sys.argv[2].split(',')
pat=re.compile(r'\[3421 t=([0-9.]+)s i(\d+)\] (\S+) \((\d+)\) casts (\d+) ([^\n]*?)(?: on | at |$)')
d=collections.defaultdict(lambda: collections.defaultdict(list))
for line in open(log,errors='replace'):
    m=pat.search(line)
    if m and m.group(2) in insts:
        d[m.group(2)][(m.group(5),m.group(6).strip())].append(float(m.group(1)))
keep={'1288538','1289153','1289192','1289201','1289994','1290809','1290814','1290516','1290956','1291404','1291478','1295107','1295115','1303196','1292505','1290336','1308556','1294293','1306872'}
for i in insts:
    print(f'== instance {i}')
    for (sp,name),ts in sorted(d[i].items(),key=lambda x:x[1][0]):
        if sp in keep:
            print(f'  {sp} {name[:22]:22} n {len(ts):3}  {[round(t,1) for t in ts[:14]]}')
