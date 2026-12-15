import sys, re, collections, statistics
E = sys.argv[1]
sides = [('before', 'before-windows.txt'), ('after1', 'after1-windows.txt'), ('after2', 'after2-windows.txt'), ('after3', 'after3-windows.txt'), ('after4', 'after4-windows.txt'), ('final', 'final-windows.txt')]
data = {}
ref = {}
for side, f in sides:
    w = collections.defaultdict(list)
    for l in open(E + '/' + f):
        m = re.match(r'\s*(\d+)-(\d+)\s+(\d+)\s+(\S+)', l)
        if m:
            w[int(m.group(1))].append(float(m.group(3)))
            if m.group(4) != '-': ref[int(m.group(1))] = float(m.group(4))
    data[side] = w
print('%-8s %6s ' % ('window', 'ref') + ' '.join('%14s' % s for s, _ in sides))
for t0 in range(0, 230, 10):
    row = '%3d-%-4d %6s ' % (t0, t0 + 10, '%.0f' % ref[t0] if t0 in ref else '-')
    for s, _ in sides:
        v = data[s].get(t0, [])
        if v:
            m = statistics.mean(v)
            row += '%14s' % ('%.0f (%s)' % (m, '%.2f' % (m / ref[t0]) if t0 in ref else '-'))
        else:
            row += '%14s' % '-'
        row += ' '
    print(row)
