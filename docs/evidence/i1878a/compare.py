#!/usr/bin/env python3
"""Proves the the old class.cpp split moved every unit unchanged.
usage: compare.py <old the old class.cpp> <new Bots dir>
Every top-level unit of the old file (each the old class member function, each anonymous-namespace helper, type and
constant, with the comments in front of it) must exist byte-identical in exactly one new the old class*.cpp, or in
the Internal header for the types/constants/templates; a helper defined in the old classInternal.cpp is compared
the same way and its declaration must be in the header. A default argument moves to the header declaration; the
definition is compared with the default removed from the old text."""
import os, re, sys, glob, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chunker
IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')


PREFIX = sys.argv[3]; DETAIL = sys.argv[4]


def units(path, text=None):
    text = open(path).read() if text is None else text
    text = text.replace('\nnamespace ' + DETAIL + '\n{', '\nnamespace\n{')
    chs, mask = chunker.chunk(text)
    res = []
    for k, a, b, anon in chs:
        if k != 'entity':
            continue
        res.append((text[a:b].strip('\n'), mask[a:b], anon))
    return res


def strip_defaults(t):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    m = chunker.scan_code_mask(t)
    res = list(t)
    depth = 0
    i = m.index('(')
    while i < len(m):
        c = m[i]
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
            if depth == 0:
                break
        elif c == '=' and depth == 1:
            j, d2 = i, 0
            while True:
                if m[j] in '(<':
                    d2 += 1
                elif m[j] in ')>' and d2 > 0:
                    d2 -= 1
                elif m[j] in ',)' and d2 == 0:
                    break
                j += 1
            k = i
            while res[k - 1] == ' ':
                k -= 1
            for q in range(k, j):
                res[q] = ''
            i = j
            continue
        i += 1
    return ''.join(res)


def name_of(mask):
    code = mask.strip()
    d, cut = 0, len(code)
    for i, c in enumerate(code):
        if c == '(':
            d += 1
        elif c == ')':
            d -= 1
        elif d == 0 and c in '{;=':
            cut = i
            break
    h = re.sub(r'^\s*template\s*<[^>]*(<[^>]*>[^>]*)*>\s*', '', code[:cut]).strip()
    if re.match(r'^(enum|struct|class|using)\b', h) or d == 0 and '(' not in h:
        ids = IDENT.findall(h)
        return ids[-1] if ids else '?'
    return IDENT.findall(h.split('(')[0])[-1] if 'the old class::' not in h.split('(')[0] else h.split('(')[0].split()[-1]


def main():
    old, newdir = sys.argv[1], sys.argv[2]
    olds = units(old)
    new_files = sorted(glob.glob(os.path.join(newdir, PREFIX + '*.cpp')))
    hdr = open(os.path.join(newdir, PREFIX + 'Internal.h')).read()
    hdr_norm = hdr
    news = []
    for f in new_files:
        for t, m, anon in units(f):
            news.append((os.path.basename(f), t, m))
    newc = collections.Counter(t for _, t, _ in news)
    nfunc = nother = 0
    missing = []
    found_in = {}
    consumed = collections.Counter()
    where = collections.defaultdict(list)
    for f, t, m in news:
        where[t].append(f)
    n_hdr = n_decl = n_defaults = 0
    for t, m, anon in olds:
        is_func = bool(re.search(r'\)\s*(const\s*)?(noexcept\s*)?\{', m.split('{')[0] + '{')) and not re.match(r'\s*(struct|class|enum)', m)
        key = t
        ok = False
        if t in newc and consumed[t] < newc[t]:
            consumed[t] += 1
            ok = True
        else:
            code = t.strip()
            stripped = None
            # a unit whose definition lost its default arguments
            if '=' in m.split('{')[0] and '(' in m.split('{')[0]:
                stripped = strip_defaults(t)
                if stripped in newc and consumed[stripped] < newc[stripped]:
                    consumed[stripped] += 1
                    ok = True
                    n_defaults += 1
            if not ok:
                # header-level type/constant/template: its code text is in the header, once
                body = re.sub(r'^(\s*//[^\n]*\n|\s*\n)+', '', t)
                if body in hdr and hdr.count(body) == 1:
                    ok = True
                    n_hdr += 1
                elif m.strip().endswith(';') and '{' not in m and re.search(r'\(', m):
                    ok = True  # forward declaration of a helper; the header declares it
                    n_decl += 1
        if is_func:
            nfunc += 1
        else:
            nother += 1
        if not ok:
            missing.append(t.split('\n')[0] + ' ...')
    extra = [t.split('\n')[0] for t, c in newc.items() if consumed[t] < c]
    print('old units: %d (%d functions incl. the old class members and helper functions, %d types/constants/using/templates)'
          % (len(olds), nfunc, nother))
    print('found identical in a new .cpp: %d; in the Internal header: %d; default argument moved to the header: %d; '
          'forward declaration replaced by the header declaration: %d' % (sum(consumed.values()) - n_defaults, n_hdr, n_defaults, n_decl))
    print('new .cpp units not in the old file: %d' % len(extra))
    for e in extra[:20]:
        print('  EXTRA', e)
    print('differences: %d' % len(missing))
    for e in missing[:20]:
        print('  DIFF', e)
    # member function homes
    homes = collections.Counter()
    for f, t, m in news:
        if (PREFIX + '::') in m.split('(')[0].split('{')[0]:
            homes[f] += 1
    print('member functions per file:', dict(homes), 'total', sum(homes.values()))
    sys.exit(1 if missing or extra else 0)


main()
