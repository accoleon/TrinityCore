#!/usr/bin/env python3
"""Split one .cpp into parts. Usage:
  gen2.py SRC OUTDIR RANGES FILES HOME DETAILNS HDRNAME [HDRGLOBAL_LINES]
RANGES  'a-b:0,c-d:1,...' (line ranges -> part index), FILES 'F0,F1,..' (part file stems), HOME = part index holding the
shared definitions, DETAILNS = namespace for shared top-level helpers, HDRGLOBAL_LINES = start lines of global items
(not helpers) that go to the header verbatim (e.g. a nested class definition two parts construct)."""
import sys, re, json, collections, os
sys.path.insert(0, '.')
from scan import scan
SRC, OUT, RANGES, FILES, HOME, DET, HDRNAME = sys.argv[1:8]
PUBDIR = os.environ.get('PUBDIR', SRC)
HDRGLOBAL = [int(x) for x in sys.argv[8].split(',')] if len(sys.argv) > 8 and sys.argv[8] else []
FILES = FILES.split(','); HOME = int(HOME)
ranges = []
for r in RANGES.split(','):
    ab, p = r.split(':'); a, b = ab.split('-'); ranges.append((int(a), int(b), int(p)))
def part_of(line):
    for a, b, p in ranges:
        if a <= line <= b: return p
    raise SystemExit(f'line {line} in no range')
src, items = scan(SRC)
L = src.split('\n')
if L[-1] == '': L = L[:-1]
prev = 0
for it in items:
    it['cstart'] = prev + 1; prev = it['end']
def text(it): return '\n'.join(L[it['cstart']-1:it['end']]) + '\n'
ID = re.compile(r'[A-Za-z_]\w*$')
# ---- classify
def is_node(it):
    if it['kind'] in ('pp', 'ns_open', 'ns_close') or not it['name'] or '::' in it['name']: return False
    if it['start'] in HDRGLOBAL: return False
    if '<anon>' in it['ns']: return True
    if it['text_toks'][:1] == ['static']: return True
    if it['ns'] and it['kind'] in ('type', 'var', 'decl') and '(' not in it['text_toks'][:3]: return True   # named-ns type/table
    return False
import glob
from scan import clean
PUB = ''.join(clean(open(f).read()) for f in glob.glob(os.path.join(os.path.dirname(os.path.abspath(PUBDIR)), '*.h')) if not f.endswith('Internal.h'))
def undeclared_named_func(it):
    return (it['kind'] == 'func' and it['ns'] and '<anon>' not in it['ns'] and it['name'] and '::' not in it['name']
            and it['text_toks'][:1] != ['static'] and not re.search(r'\b' + re.escape(it['name']) + r'\s*\(', PUB))
nodes = collections.OrderedDict(); alias = {}
for it in items:
    it['node'] = is_node(it) or undeclared_named_func(it)
    if it['node'] and it['name'] == ':': it['name'] = f"<enum@{it['start']}>"
    if it['node']: nodes.setdefault(it['name'], []).append(it)
    if it['node'] and it['kind'] == 'type' and 'enum' in it['text_toks'][:3]:
        t = it['text_toks']; k = t.index('{'); d = 0
        for j in range(k + 1, len(t)):
            if t[j] in '({[': d += 1
            elif t[j] in ')}]':
                if d == 0: break
                d -= 1
            elif d == 0 and ID.match(t[j]) and t[j-1] in ('{', ','): alias[t[j]] = it['name']
def outer_ns(it): return [x for x in it['ns'] if x != '<anon>']
def is_func(n): return any(i['kind'] == 'func' for i in nodes[n]) or all(i['kind'] == 'decl' and '(' in i['text_toks'] and '=' not in i['text_toks'] and i['text_toks'][0] not in ('using', 'constexpr') for i in nodes[n])
def head_toks(it):
    t = it['text_toks']; return t[:t.index('{')] if '{' in t else t
def cls(n):
    its = nodes[n]
    if is_func(n):
        if any(i['text_toks'][0] == 'template' or 'inline' in head_toks(i) or 'constexpr' in head_toks(i) for i in its if i['kind'] == 'func'): return 'header'
        return 'split'
    for i in its:
        t = i['text_toks']
        if i['kind'] == 'type' or t[0] in ('using', 'typedef', 'constexpr', 'enum', 'struct', 'class'): return 'header'
        if 'const' in t[:t.index('=')] if '=' in t else False: return 'header'
    return 'state'
def refs(it, sig_only=False):
    """node names referenced by item tokens (precise-ish)."""
    t = it['text_toks']
    if sig_only: t = head_toks(it)
    out = set()
    for k, tok in enumerate(t):
        if tok in alias and t[k-1:k] not in (['.'], ['->']):
            if not (t[k-1:k] == ['::'] and k >= 2 and t[k-2] not in [x for i in nodes[alias[tok]] for x in outer_ns(i)] + [alias[tok]]):
                out.add(alias[tok])
            continue
        if tok not in nodes or not ID.match(tok): continue
        p1 = t[k-1] if k else ''
        if p1 in ('.', '->'): continue
        if p1 == '::':
            q = t[k-2] if k >= 2 else ''
            if (not ID.match(q) or q in ('return', 'case', 'else', 'do', 'throw', 'new', 'delete', 'and', 'or', 'not', 'const', 'auto')) and not outer_ns(nodes[tok][0]): q = None   # '::Name': the global scope, where a top-level helper is found
            if q is not None and q not in [x for i in nodes[tok] for x in outer_ns(i)] and q != DET: continue
        if is_func(tok):
            nx = t[k+1] if k + 1 < len(t) else ''
            if nx not in ('(', '<') and not (p1 in ('&', '(', ',', '=', 'return') and nx in (',', ')', ';')): continue
        out.add(tok)
    return out
users = collections.defaultdict(set)
for it in items:
    if it['kind'] in ('pp', 'ns_open', 'ns_close') or it['node']: continue
    p = part_of(it['start'])
    for n in refs(it): users[n].add(p)
    if it['start'] in HDRGLOBAL:
        for n in refs(it): users[n] |= set(range(len(FILES)))
def home_of(n):
    its = nodes[n]
    if any(len(i['ns']) > 1 or (i['ns'] and i['ns'][0] != '<anon>') for i in its):   # inside a named namespace: stays where it is
        return part_of([i for i in its if i['kind'] != 'decl' or len(its) == 1][-1]['start'])
    return part_of([i for i in its if i['kind'] != 'decl' or len(its) == 1][-1]['start'])
for _e in filter(None, os.environ.get('EXTRA_USERS','').split(',')):
    _n,_p=_e.split(':'); users[_n].add(int(_p))
root_users = {n: set(users[n]) for n in nodes}
prev_users = None
for _round in range(50):
    cur = {n: set(root_users[n]) for n in nodes}
    src_users = prev_users or root_users
    # propagate within the round to a fixed point, classifying each node by the previous round's users
    changed = True
    while changed:
        changed = False
        for n in nodes:
            u = cur[n] | (src_users[n] if prev_users is None else set())
            u = cur[n]
            if not u: continue
            c = cls(n); single = len(src_users[n] | u) == 1 if prev_users is None else len(prev_users[n]) == 1
            for it in nodes[n]:
                if single or c == 'header': want = {n2: set(u) for n2 in refs(it) - {n}}
                else:
                    want = {n2: {home_of(n)} for n2 in refs(it) - {n}}
                    for n2 in refs(it, sig_only=True) - {n}: want[n2] = set(u)
                for n2, s2 in want.items():
                    if not s2 <= cur[n2]:
                        cur[n2] |= s2; changed = True
    if cur == prev_users: break
    prev_users = cur
users = collections.defaultdict(set, prev_users)
place = {}
for n in nodes:
    u = users[n]; c = cls(n)
    if not u: place[n] = ('unused',)
    elif len(u) == 1: place[n] = ('part', next(iter(u)))
    elif c == 'header': place[n] = ('header',)
    elif c == 'split': place[n] = ('split', home_of(n))
    else: place[n] = ('state', home_of(n))
json.dump({n: dict(place=place[n], users=sorted(users[n]), cls=cls(n), at=nodes[n][0]['start'], ns=nodes[n][0]['ns'],
                   lines=sum(i['end'] - i['start'] + 1 for i in nodes[n])) for n in nodes}, open(f'{OUT}/placement.json', 'w'), indent=1)
# ---- emit helpers
def strip_defaults(head):
    """'f(A a = 1, B b)' -> 'f(A a /*= 1*/, B b)' over the outermost parameter list of a definition head."""
    i = head.index('(')
    out = head[:i+1]; depth = 0; seg = ''; j = i + 1
    while j < len(head):
        ch = head[j]
        if ch in '(<{[': depth += 1
        elif ch in ')>}]':
            if depth == 0 and ch == ')': break
            depth -= 1
        if ch == ',' and depth == 0:
            out += _seg(seg) + ','; seg = ''
        else: seg += ch
        j += 1
    out += _seg(seg) + head[j:]
    return out
def _seg(s):
    m = re.search(r'\s*=\s*', s)
    if not m: return s
    tail = s[m.end():]; ws = re.match(r'(.*?)(\s*)$', tail, re.S)
    return s[:m.start()] + ' /*= ' + ws.group(1) + '*/' + ws.group(2)
from scan import clean as _clean
CL = _clean(src).split('\n')
def def_head_split(it):
    """(line offset, column) of the body's opening brace: the first '{' outside parentheses"""
    d = 0
    for k in range(it['end'] - it['start'] + 1):
        for col, ch in enumerate(CL[it['start']-1+k]):
            if ch in '(': d += 1
            elif ch == ')': d -= 1
            elif ch == '{' and d == 0: return k, col
    raise SystemExit('no body ' + it['name'])
def split_def_text(it):
    k, col = def_head_split(it)
    pre = '\n'.join(L[it['cstart']-1:it['start']-1])
    head = '\n'.join(L[it['start']-1:it['start']-1+k] + [L[it['start']-1+k][:col]])
    rest = L[it['start']-1+k][col:]
    after = '\n'.join(L[it['start']+k:it['end']])
    h2 = head
    h2 = re.sub(r'^(\s*)static ', r'\1', h2)
    if '=' in h2: h2 = strip_defaults(h2)
    return (pre + '\n' if pre or it['cstart'] < it['start'] else '') + h2 + rest + ('\n' + after if after else '') + '\n'
def decl_text(it):
    k, col = def_head_split(it)
    head = '\n'.join(L[it['start']-1:it['start']-1+k] + [L[it['start']-1+k][:col]]).rstrip()
    head = re.sub(r'^(\s*)static ', r'\1', head)
    lead = len(head) - len(head.lstrip(' '))
    if lead < 4: head = '\n'.join(('    ' + x) if x.strip() else x for x in head.split('\n'))
    elif lead > 4: head = '\n'.join(x[lead-4:] if x[:lead-4].strip() == '' else x for x in head.split('\n'))
    return head + ';\n'
def state_decl(it):
    t = L[it['start']-1].rstrip()
    return re.sub(r'^(\s*)', r'\1extern ', t.split('=')[0].split('{')[0].rstrip().rstrip(';')) + ';\n'
# ---- header
hdr = []   # list of (namespace path tuple, text)
for it in items:
    if it['start'] in HDRGLOBAL: hdr.append(((), text(it))); continue
    if not it['node']: continue
    pl = place[it['name']]
    ns = tuple(outer_ns(it)) or (DET,)
    if pl[0] == 'header': hdr.append((ns, text(it)))
    elif pl[0] in ('split',):
        if it['kind'] == 'func': hdr.append((ns, decl_text(it)))
    elif pl[0] == 'state': hdr.append((ns, state_decl(it)))
# ---- parts
def is_top_internal(it): return it['ns'] == ['<anon>'] or (it['ns'] == [] and it['text_toks'][:1] == ['static'])
def emit_entry(it, pi):
    """(tag, text) for an item in part pi, or None. tag 'detail' = a top-level shared definition (wrapped in DET)."""
    if it['start'] in HDRGLOBAL: return None
    if it['node']:
        pl = place[it['name']]
        if pl[0] == 'part': return ('plain', text(it)) if pl[1] == pi else None
        if pl[0] == 'unused': return ('plain', text(it)) if part_of(it['start']) == pi else None
        if pl[0] == 'header': return None
        if pl[1] != pi: return None
        if not outer_ns(it) and is_top_internal(it):         # top-level shared definition -> DET
            if it['kind'] == 'func': return ('detail', split_def_text(it))
            if pl[0] == 'state': return ('detail', text(it))
            return None                                       # a forward declaration: the header replaces it
        if '<anon>' in it['ns']:                              # nested anonymous namespace: after the block, in its namespace
            if it['kind'] == 'func': return ('after', split_def_text(it))
            if pl[0] == 'state': return ('after', text(it))
            return None
        return ('plain', text(it))                            # named-namespace function: stays in place
    return ('plain', text(it)) if part_of(it['start']) == pi else None
def runs(entries, open_text, close_text, top):
    """join (tag, text) entries of one anonymous block: plain runs inside the block, detail runs in DET."""
    out = []; first = True; k = 0
    while k < len(entries):
        tag = entries[k][0]; j = k
        while j < len(entries) and entries[j][0] == tag: j += 1
        chunk = ''.join(t for _, t in entries[k:j])
        if tag == 'plain':
            out.append((open_text if first else '\nnamespace\n{\n') + chunk + (close_text if j == len(entries) else '}\n'))
            first = False
        else:
            if not chunk.startswith('\n'): chunk = '\n' + chunk
            out.append(f'\nnamespace {DET}\n{{' + chunk + f'}} // namespace {DET}\n')
        k = j
    return ''.join(out)
for pi, fname in enumerate(FILES):
    stack = []; body = []
    for it in items:
        if it['kind'] == 'pp': continue
        if it['kind'] == 'ns_open': stack.append([it, [], []]); continue
        if it['kind'] == 'ns_close':
            op, content, after = stack.pop()
            if op['name'] == '<anon>':
                blk = runs(content, text(op), text(it), not stack) if content else ''
            else:
                blk = (text(op) + ''.join(t for _, t in content) + text(it)) if content else ''
            tgt = stack[-1][1] if stack else body
            if blk: tgt.append(('plain', blk))
            for t in after: tgt.append(('plain', t))
            continue
        e = emit_entry(it, pi)
        if not e: continue
        if e[0] == 'after': stack[-2][1].append(('plain', '')) if False else stack[-1][2].append(e[1]); continue
        (stack[-1][1] if stack else body).append(e)
    # top-level (global) detail entries: wrap runs
    out = []; k = 0
    while k < len(body):
        tag = body[k][0]; j = k
        while j < len(body) and body[j][0] == tag: j += 1
        chunk = ''.join(t for _, t in body[k:j])
        out.append(chunk if tag == 'plain' else f'namespace {DET}\n{{\n' + chunk + f'}} // namespace {DET}\n')
        k = j
    open(f'{OUT}/{fname}.body', 'w').write(''.join(out))
# header text grouped by namespace runs
h = []; cur = None
for ns, t in hdr:
    if ns != cur:
        if cur: h.append('} // namespace ' + '::'.join(cur) + '\n')
        if ns: h.append('\nnamespace ' + '::'.join(ns) + '\n{\n')
        cur = ns
    h.append(t)
if cur: h.append('} // namespace ' + '::'.join(cur) + '\n')
open(f'{OUT}/header.body', 'w').write(''.join(h))
open(f'{OUT}/license.txt', 'w').write('\n'.join(L[:items[0]['start']-1]) + '\n')
open(f'{OUT}/macros.txt', 'w').write(''.join(text(it) for it in items if it['kind'] == 'pp' and not L[it['start']-1].startswith('#include')))
open(f'{OUT}/includes.txt', 'w').write('\n'.join(L[it['start']-1] for it in items if it['kind'] == 'pp') + '\n')
c = collections.Counter(str(v[0]) + (':' + str(v[1]) if len(v) > 1 else '') for v in place.values())
print(c)
for n, v in place.items():
    if v[0] not in ('part',): print(f"  {nodes[n][0]['start']:6d} {v} {cls(n)} {'/'.join(nodes[n][0]['ns']) or '-'} {n} users={sorted(users[n])}")
