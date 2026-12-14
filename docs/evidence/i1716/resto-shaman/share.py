import re, sys
for f in sys.argv[1:]:
    ref = open(f).read()
    hp = re.search(r'^HPS\s+([\d.]+)\s+([\d.]+)', ref, re.M); raid = (float(hp.group(1)), float(hp.group(2)))
    kt = re.search(r'kill time ([\d.]+) s against the reference ([\d.]+) s, band ([\d.]+) - ([\d.]+) s', ref)
    sec = ref.split('Each bot against its own reference player')[1]
    deaths = re.search(r'^Deaths?\b.*', ref, re.M)
    out = []
    for m in re.finditer(r'^(\w+)\s+(\S+)\s+against (.+?)\s+\(item level', sec, re.M):
        n, spec = m.group(1), m.group(2)
        body = sec[m.end():m.end()+400]
        a = re.search(r'healing ([\d.]+) / ([\d.]+) k/s', body)
        if spec.split('-')[1] in ('Restoration','Holy','Discipline','Mistweaver','Preservation') and a:
            h, rh = float(a.group(1)), float(a.group(2))
            out.append('%s %s share %.1f%% ref %.1f%% ratio %.2f tot %.2f' % (n, spec, 100*h/raid[0], 100*rh/raid[1], (h/raid[0])/(rh/raid[1]), h/rh))
    print(f.split('/')[-1], 'raid hps %.1f / %.1f k/s' % raid, 'kill', kt.group(1) if kt else '?')
    print('  ' + '\n  '.join(out))
