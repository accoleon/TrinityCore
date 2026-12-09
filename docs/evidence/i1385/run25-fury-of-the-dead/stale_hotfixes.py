"""List hotfixes rows (VerifiedBuild < build) whose values differ from the loaded DB2 files."""
import sys, os, re, json, subprocess, struct, math
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
import wowdb2
from wowdb2 import wdc5
TREE = sys.argv[1]; DBC = '/home/accoleon/wowmidnight/data/dbc/enUS'; OUT = sys.argv[2]; TOL = float(sys.argv[3]) if len(sys.argv) > 3 else 1e-5
SRC = TREE + '/src/server'
hdb = open(SRC + '/database/Database/Implementation/HotfixDatabase.cpp').read()
# join adjacent C string literals
stmts = {}
for m in re.finditer(r'PrepareStatement\((HOTFIX_SEL_\w+),\s*((?:"[^"]*"\s*)+)', hdb):
    sql = ''.join(re.findall(r'"([^"]*)"', m.group(2)))
    mm = re.match(r'SELECT (.*?) FROM (\w+) WHERE', sql)
    if mm: stmts[m.group(1)] = ([c.strip().strip('`') for c in mm.group(1).split(',')], mm.group(2))
li = open(SRC + '/game/DataStores/DB2LoadInfo.h').read()
loadinfo = dict(re.findall(r'struct (\w+)\n\{.*?(HOTFIX_SEL_\w+) \};', li, re.S))
stores = open(SRC + '/game/DataStores/DB2Stores.cpp').read()
file2li = dict(re.findall(r'\("(\w+)\.db2", &(\w+)::Instance\)', stores))
UNESC = re.compile(r'\\(.)'); ESC = {'n': '\n', 't': '\t', 'r': '\r', '0': '\0', '\\': '\\'}
def sqlrows(sql):
    p = subprocess.run(['docker', 'exec', 'wow-i1385ah-db', 'mysql', '-uroot', '-ptrinitycore', '-B', '-N', 'hotfixes', '-e', sql], capture_output=True)
    if p.returncode: raise RuntimeError(p.stderr.decode()[-300:])
    rows = []
    for line in p.stdout.decode('utf-8', 'replace').split('\n'):
        if not line: continue
        rows.append([None if v == 'NULL' else UNESC.sub(lambda m: ESC[m.group(1)], v) for v in line.split('\t')])
    return rows
hashes = {}
for f in os.listdir(DBC):
    if f.endswith('.db2'):
        with open(os.path.join(DBC, f), 'rb') as fh: hashes[wdc5._HEADER.unpack(fh.read(wdc5._HEADER.size))[7]] = f[:-4]
# latest push per (table, record)
hd = sqlrows('SELECT Id, TableHash, RecordId, Status, VerifiedBuild FROM hotfix_data ORDER BY Id')
latest = {}
for i, th, rid, st, vb in hd: latest[(int(th), int(rid))] = (int(st), int(vb), int(i))
bytable = {}
for (th, rid), (st, vb, i) in latest.items(): bytable.setdefault(th, []).append((rid, st, vb))
def same(a, b):
    if a is None or b is None: return (a in (None, '', 0)) and (b in (None, '', 0))
    if isinstance(b, float) or isinstance(a, float):
        a, b = float(a), float(b)
        return a == b or abs(a - b) <= TOL * max(1.0, abs(a), abs(b))
    if isinstance(b, int):
        a = int(float(a)); 
        return a == b or any((a - b) % (1 << n) == 0 and abs(a) < (1 << n) and abs(b) < (1 << n) for n in (8, 16, 32, 64))
    return str(a).replace('\r\n', '\n').strip() == str(b).replace('\r\n', '\n').strip()
out = open(OUT, 'w'); summary = []
for th, recs in sorted(bytable.items(), key=lambda kv: -len(kv[1])):
    name = hashes.get(th)
    if not name or name not in file2li or file2li[name] not in loadinfo or loadinfo[file2li[name]] not in stmts:
        summary.append((name or th, 'no server table', len(recs))); continue
    cols, table = stmts[loadinfo[file2li[name]]]
    try: db2 = wowdb2.open_table(name, directory=DBC)
    except Exception as e: summary.append((name, 'wowdb2: %s' % e, len(recs))); continue
    fnames = [db2.layout.index_name] + list(db2.field_names)
    if [c.lower() for c in cols if c.lower() in map(str.lower, fnames)] != [c.lower() for c in cols]:
        # fall back to position
        miss = [c for c in cols if c.lower() not in map(str.lower, fnames)]
        if len(cols) != len(set(fnames)): summary.append((name, 'column mismatch %s' % miss[:5], len(recs))); continue
        colmap = dict(zip(cols, fnames))
    else:
        lower = {f.lower(): f for f in fnames}; colmap = {c: lower[c.lower()] for c in cols}
    valid = {rid for rid, st, vb in recs if st == 1}
    removed = {rid for rid, st, vb in recs if st == 2}
    rows = {}
    if valid:
        idpos = [i for i, c in enumerate(cols) if colmap[c] == db2.layout.index_name][0]
        for r in sqlrows('SELECT %s, VerifiedBuild FROM `%s` WHERE VerifiedBuild > 0' % (', '.join('`%s`' % c for c in cols), table)):
            rows[int(r[idpos])] = r
    nd = nsame = nabsent = nrem = 0
    for rid in sorted(valid):
        r = rows.get(rid)
        d = db2.by_id.get(rid)
        if r is None or d is None: nabsent += 1; continue
        diffs = []
        for c, v in zip(cols, r):
            dv = d.id if colmap[c] == db2.layout.index_name else d.get(colmap[c])
            if not same(v, dv): diffs.append((c, v, dv))
        if diffs:
            nd += 1
            out.write(json.dumps({'table': table, 'db2': name, 'hash': th, 'id': rid, 'status': 1, 'build': int(r[-1]), 'diffs': diffs}, default=str) + '\n')
        else: nsame += 1
    for rid in sorted(removed):
        if rid in db2.by_id:
            nrem += 1
            out.write(json.dumps({'table': table, 'db2': name, 'hash': th, 'id': rid, 'status': 2, 'diffs': []}) + '\n')
    summary.append((name, 'valid=%d differ=%d same=%d absent=%d removed_but_in_db2=%d/%d' % (len(valid), nd, nsame, nabsent, nrem, len(removed)), len(recs)))
for s in summary: print(*s, sep='\t')
