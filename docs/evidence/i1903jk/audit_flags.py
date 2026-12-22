"""audit_flags.py AUDIT_DIR TABLE.md : every spell `talent-audit` flags dummy-unhandled, with the table's result for it."""
import glob, re, sys
R = {}
for l in open(sys.argv[2]):
    c = l.split(' | ')
    if l.startswith('| ') and len(c) >= 6 and (m := re.search(r' (\d+)$', c[0])): R[int(m[1])] = (c[-1].strip(' |\n'), c[3], c[4][:110])
for f in sorted(glob.glob(sys.argv[1] + '/*-*.txt')):
    print('##', f.split('/')[-1][:-4]); t = open(f).read()
    for b in re.split(r'\n(?=\d{3,7} )', t)[1:]:
        h = b.split('\n')[0]
        if 'dummy-unhandled' not in h: continue
        i, n = int(h.split()[0]), re.sub(r'\s{2,}.*', '', h.split(None, 1)[1]); why = re.search(r'-> (.*)', b)[1]
        print(f'- {n} {i}: ' + ('/ '.join(R[i]) if i in R else 'NOT IN TABLE; ' + why[:150]))
