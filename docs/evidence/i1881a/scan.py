#!/usr/bin/env python3
"""Top-level item scanner for a C++ file: partitions the file into line-aligned chunks."""
import re, sys, json

def clean(src):
    out = []; i = 0; n = len(src)
    while i < n:
        c = src[i]
        if src.startswith('//', i):
            j = src.find('\n', i); j = n if j < 0 else j
            out.append(' ' * (j - i)); i = j; continue
        if src.startswith('/*', i):
            j = src.find('*/', i + 2) + 2
            out.append(''.join(ch if ch == '\n' else ' ' for ch in src[i:j])); i = j; continue
        m = re.match(r'(?:u8|u|U|L)?R"([^(\s]*)\(', src[i:i+40])
        if m and (i == 0 or not (src[i-1].isalnum() or src[i-1] == '_')):
            end = src.find(')' + m.group(1) + '"', i + m.end())
            end += len(m.group(1)) + 2
            out.append('"' + ''.join(ch if ch == '\n' else ' ' for ch in src[i+1:end-1]) + '"'); i = end; continue
        if c == '"' or (c == "'" and not (i > 0 and (src[i-1].isalnum()) and re.match(r'[0-9A-Fa-fxX\']', src[i-1]) and _innum(src, i))):
            q = c; j = i + 1
            while j < n and src[j] != q:
                j += 2 if src[j] == '\\' else 1
            out.append(q + ' ' * (j - i - 1) + q); i = j + 1; continue
        out.append(c); i += 1
    return ''.join(out)

def _innum(src, i):
    # digit separator: preceded by a number token
    j = i - 1
    while j >= 0 and (src[j].isalnum() or src[j] in "'._"):
        j -= 1
    tok = src[j+1:i]
    return bool(re.match(r'[0-9]', tok))

TOK = re.compile(r'[A-Za-z_]\w*|::|->|[{}()\[\];=<>,]|\S')

def scan(path):
    src = open(path).read()
    cl = clean(src)
    lines_start = [0]
    for k, ch in enumerate(cl):
        if ch == '\n': lines_start.append(k + 1)
    import bisect
    def lineof(pos): return bisect.bisect_right(lines_start, pos)  # 1-based
    items = []
    ns_stack = []  # names of open namespaces
    pos = 0; n = len(cl)
    toks = [(m.group(0), m.start()) for m in TOK.finditer(cl)]
    # preprocessor lines: mark tokens on lines starting with '#'
    pp_lines = set()
    for ln, s in enumerate(cl.split('\n'), 1):
        if s.lstrip().startswith('#'): pp_lines.add(ln)
    t = 0; T = len(toks)
    while t < T:
        tok, p = toks[t]
        ln = lineof(p)
        if ln in pp_lines:
            while t < T and lineof(toks[t][1]) == ln: t += 1
            items.append(dict(kind='pp', start=ln, end=ln, name=None, ns=list(ns_stack), text_toks=[]))
            continue
        if tok == 'namespace':
            # namespace X { / namespace { / namespace A = B;
            u = t + 1; name = []
            while toks[u][0] not in ('{', ';', '='):
                name.append(toks[u][0]); u += 1
            if toks[u][0] == '{':
                nm = ''.join(name) or '<anon>'
                items.append(dict(kind='ns_open', start=ln, end=lineof(toks[u][1]), name=nm, ns=list(ns_stack), text_toks=[]))
                ns_stack.append(nm); t = u + 1; continue
        if tok == '}' and ns_stack:
            nm = ns_stack.pop()
            e = t
            if t + 1 < T and toks[t+1][0] == ';': e = t + 1
            items.append(dict(kind='ns_close', start=ln, end=lineof(toks[e][1]), name=nm, ns=list(ns_stack), text_toks=[]))
            t = e + 1; continue
        # a declaration / definition
        start = t; depth = 0; head = []; body_kind = None
        u = t
        while True:
            tk = toks[u][0]
            if tk in '([':
                depth += 1
            elif tk in ')]':
                depth -= 1
            elif tk == '{' and depth == 0:
                headtoks = [x[0] for x in toks[start:u]]
                _h = _strip_template(headtoks)
                is_class = any(k in _h for k in ('struct', 'class', 'enum', 'union')) and '(' not in _h[:_first(_h, ('struct','class','enum','union'))]
                _unused = any(k in headtoks for k in ('struct', 'class', 'enum', 'union')) and '(' not in headtoks[:_first(headtoks, ('struct','class','enum','union'))]
                is_init = '=' in [x for x in _top(headtoks)]
                # match braces
                d = 1; v = u + 1
                while d:
                    if toks[v][0] == '{': d += 1
                    elif toks[v][0] == '}': d -= 1
                    v += 1
                if is_class or is_init or '(' not in headtoks or _is_brace_var(headtoks):
                    # continue to ';'
                    u = v; depth = 0
                    while toks[u][0] != ';':
                        if toks[u][0] == '{':
                            d = 1; u += 1
                            while d:
                                if toks[u][0] == '{': d += 1
                                elif toks[u][0] == '}': d -= 1
                                u += 1
                            continue
                        u += 1
                    end = u
                    kind = 'type' if (is_class and not is_init) else 'var'
                else:
                    end = v - 1; kind = 'func'
                break
            elif tk == ';' and depth == 0:
                end = u; headtoks = [x[0] for x in toks[start:u]]
                kind = 'decl'
                break
            u += 1
        allt = [x[0] for x in toks[start:end+1]]
        it = dict(kind=kind, start=lineof(toks[start][1]), end=lineof(toks[end][1]), ns=list(ns_stack), text_toks=allt)
        it['name'] = _name(it, headtoks)
        items.append(it)
        t = end + 1
    return src, items

def _first(h, keys):
    for i, x in enumerate(h):
        if x in keys: return i
    return len(h)

def _top(h):
    d = 0; out = []
    for x in h:
        if x in '(<[': d += 1
        elif x in ')>]': d -= 1
        elif d == 0: out.append(x)
    return out

def _is_brace_var(h):
    # `Type name{...}` where the '(' is only inside template args: no '(' at angle-depth 0
    d = 0
    for x in h:
        if x == '<': d += 1
        elif x == '>': d -= 1
        elif x == '(' and d <= 0: return False
    return True

def _strip_template(h):
    if h and h[0] == 'template':
        d = 0
        for i, x in enumerate(h[1:], 1):
            if x == '<': d += 1
            elif x == '>':
                d -= 1
                if d == 0: return h[i+1:]
    return h

def _name(it, head):
    h = _strip_template(head)
    if it['kind'] == 'type':
        i = _first(h, ('struct', 'class', 'enum', 'union'))
        rest = [x for x in h[i+1:] if x not in ('class', 'struct', 'final')]
        return rest[0] if rest else None
    if h and h[0] == 'using':
        return h[1]
    if h and h[0] in ('static_assert',):
        return None
    if h and h[0] == 'typedef':
        return [x for x in h if re.match(r'[A-Za-z_]', x)][-1]
    # first '(' at angle depth 0 / or '=' / '{' / '['
    d = 0
    for i, x in enumerate(h):
        if x == '<': d += 1
        elif x == '>': d -= 1
        elif d <= 0 and x in ('(', '=', '[', '{'):
            j = i - 1; parts = []
            while j >= 0 and (re.match(r'[A-Za-z_]\w*$', h[j]) or h[j] == '::'):
                parts.insert(0, h[j]); j -= 1
                if j >= 0 and h[j] != '::' and parts[0] != '::': break
            if h[i-1:i] == ['operator'] or (i >= 2 and h[i-2] == 'operator'):
                return 'operator'
            return ''.join(parts)
    ids = [x for x in h if re.match(r'[A-Za-z_]\w*$', x)]
    return ids[-1] if ids else None

if __name__ == '__main__':
    src, items = scan(sys.argv[1])
    for it in items:
        print(f"{it['start']:6d}-{it['end']:6d} {it['kind']:8s} {'/'.join(it['ns']) or '-':14s} {it['name']}")
