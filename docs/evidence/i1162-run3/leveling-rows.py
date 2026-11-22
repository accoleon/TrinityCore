import json, sys, hashlib, collections
def load(p):
    rows = collections.Counter()
    n = 0
    for line in open(p):
        r = json.loads(line)
        if r.get('instance_map') is not None:
            continue
        n += 1
        pass
        rows[json.dumps(r, sort_keys=True)] += 1
    return n, rows
na, a = load(sys.argv[1]); nb, b = load(sys.argv[2])
print('leveling rows (instance_map null): base', na, 'new', nb)
d1 = a - b; d2 = b - a
print('only in base', sum(d1.values()), 'only in new', sum(d2.values()))
keys = collections.Counter()
for k in list(d1)[:2000]:
    ka = json.loads(k)
    # find same guide/order/action row in new
    keys[(ka['guide'].split('\\')[0])] += 1
print('base-only by group', keys.most_common(5))
for k in list(d1)[:3]:
    print('BASE', k[:400])
for k in list(d2)[:3]:
    print('NEW ', k[:400])
