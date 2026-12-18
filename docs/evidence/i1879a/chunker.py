"""Top-level chunker for BotDungeonMgr.cpp: splits the file into the units that are moved as a whole
(the includes block, anonymous-namespace entities, file-scope statics, BotDungeonMgr member functions)."""
import re


def scan_code_mask(text):
    """Return a same-length string where comments, string and char literals are blanked (newlines kept)."""
    out = list(text)
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith('//', i):
            j = text.find('\n', i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = ' '
            i = j
        elif text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if text[k] != '\n':
                    out[k] = ' '
            i = j
        elif c == '"':
            j = i + 1
            while j < n and text[j] != '"':
                j += 2 if text[j] == '\\' else 1
            for k in range(i + 1, j):
                if text[k] != '\n':
                    out[k] = ' '
            i = j + 1
        elif c == "'":
            j = i + 1
            while j < n and text[j] != "'":
                j += 2 if text[j] == '\\' else 1
            for k in range(i + 1, j):
                out[k] = ' '
            i = j + 1
        else:
            i += 1
    return ''.join(out)


def chunk(text):
    """Yield (kind, start, end) char offsets. kinds: 'ns_open', 'ns_close', 'entity' (top level or inside an
    anonymous namespace), each entity carries in_anon."""
    mask = scan_code_mask(text)
    n = len(mask)
    res = []
    i = 0
    last_inc = [m for m in re.finditer(r'^#include[^\n]*\n', mask, re.M)][-1]
    pos = last_inc.end()
    # prelude (includes)
    res.append(('prelude', 0, pos, False))
    in_anon = False
    depth = 0
    start = pos
    while pos < n:
        # skip whitespace
        m = re.compile(r'\s*').match(mask, pos)
        p = m.end()
        if p >= n:
            res.append(('tail', start, n, in_anon))
            break
        if mask.startswith('namespace', p) and re.match(r'namespace\s*\n?\s*\{', mask[p:p + 40]):
            q = mask.index('{', p)
            res.append(('ns_open', start, q + 1, False))
            in_anon = True
            pos = q + 1
            start = pos
            continue
        if in_anon and mask[p] == '}':
            res.append(('ns_close', start, p + 1, False))
            in_anon = False
            pos = p + 1
            start = pos
            continue
        # scan an entity
        q = p
        paren = 0
        seen_brace = False
        while q < n:
            c = mask[q]
            if c == '(':
                paren += 1
            elif c == ')':
                paren -= 1
            elif c == '{' and paren == 0:
                # brace init after '=' keeps scanning to ';' ; function/struct body: match braces
                d = 1
                q += 1
                while d:
                    if mask[q] == '{':
                        d += 1
                    elif mask[q] == '}':
                        d -= 1
                    q += 1
                seen_brace = True
                # after the closing brace: ';' continues (struct, brace init), else a function ends here
                m2 = re.compile(r'\s*').match(mask, q)
                r = m2.end()
                if r < n and mask[r] in ';':
                    q = r + 1
                    break
                hdr = mask[p:q]
                # lambda-call or declarator continuation
                if r < n and mask[r] in '(,)=':
                    continue
                break
            elif c == ';' and paren == 0:
                q += 1
                break
            q += 1
        res.append(('entity', start, q, in_anon))
        pos = q
        start = pos
    return res, mask
