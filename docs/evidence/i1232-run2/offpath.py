import sys, re, math, collections
nodes = collections.defaultdict(list)
for i, l in enumerate(open(sys.argv[1])):
    if i == 0: continue
    f = l.split('\t'); nodes[int(f[0])].append((float(f[2]), float(f[3])))
def d(path, x, y):
    P = nodes[path]; best = 1e9
    for i in range(len(P)):
        a = P[i]; b = P[(i + 1) % len(P)]
        dx, dy = b[0]-a[0], b[1]-a[1]; L = dx*dx+dy*dy
        t = max(0, min(1, ((x-a[0])*dx+(y-a[1])*dy)/L)) if L else 0
        best = min(best, math.hypot(a[0]+t*dx-x, a[1]+t*dy-y))
    return best
for l in open(sys.argv[2]):
    m = re.match(r'== add (\d+) \+(\S+)s party (\d) pull (\d+) (.+?) spawn (\d+) patrol path (\d+) victim (\S+) add_at \((\S+),(\S+)\)', l)
    if m:
        print(m.group(1), 'party', m.group(3), 'pull', m.group(4), m.group(6), 'add_off_path_yd %.1f' % d(int(m.group(7)), float(m.group(9)), float(m.group(10))))
