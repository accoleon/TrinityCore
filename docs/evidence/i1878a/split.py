#!/usr/bin/env python3
"""Splits BotDungeonMgr.cpp into the '+PREFIX+'*.cpp subsystem files by moving whole top-level units.
usage: split.py <old BotDungeonMgr.cpp> <out dir> [--report]"""
import re, sys, os, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import chunker

CONFIGS = {
 'ai': dict(prefix='BotAI', classes=('BotAI', 'BotCastSiteScope'), detail='BotAIDetail', guard='TRINITYCORE_BOT_AI_INTERNAL_H',
   segments=[(0,'Core'),(1273,'Follow'),(2491,'Events'),(3251,'Party'),(3957,'Assist'),(5543,'Engage'),(6241,'StandSpot'),
     (7890,'MeleeGate'),(9257,'Hazard'),(10846,'Carried'),(11798,'Follow'),(11883,'Death'),(12587,'Facing'),(14140,'Core'),
     (14213,'Encounter'),(15509,'EncounterWalk'),(16493,'WalkOut'),(17053,'TankStand')],
   files=['Core','Follow','Events','Party','Assist','Engage','StandSpot','MeleeGate','Hazard','Carried','Death','Facing',
          'Encounter','EncounterWalk','WalkOut','TankStand','Internal'],
   what='BotAI'),
 'mgr': dict(prefix='BotMgr', classes=('BotMgr',), detail='BotMgrDetail', guard='TRINITYCORE_BOT_MGR_INTERNAL_H',
   segments=[(0,'Core'),(700,'Client'),(1693,'Core'),(1717,'Accounts'),(2553,'Core'),(3515,'Problems'),(3754,'Core')],
   files=['Core','Client','Accounts','Problems','Internal'], what='BotMgr'),
}
CFG = CONFIGS[sys.argv[3]]
PREFIX = CFG['prefix']
SEGMENTS = CFG['segments']
FILES = CFG['files']
SUFFIX = {f: ('' if f == 'Core' else f) for f in FILES}
CLASS_RE = re.compile(r'\b(?:' + '|'.join(CFG['classes']) + r')::~?\w+\s*$')
IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')


def fname(f):
    return PREFIX + SUFFIX[f] + '.cpp'


def seg_of(line):
    f = None
    for s, name in SEGMENTS:
        if line >= s:
            f = name
    return f


def strip_defaults(t):
    """Removes ' = default' from the parameter list of the function defined in t (declared in the header)."""
    m = chunker.scan_code_mask(t)
    res = list(t)
    depth, n = 0, 0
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
            j = i
            d2 = 0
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
            n += 1
            i = j
            continue
        i += 1
    return ''.join(res), n


def main():
    old, outdir = sys.argv[1], sys.argv[2]
    text = open(old).read()
    chunks, mask = chunker.chunk(text)
    prelude = text[chunks[0][1]:chunks[0][2]]
    lic_end = prelude.index('#include')
    license = prelude[:lic_end]
    includes = prelude[lic_end:].rstrip('\n') + '\n'

    units = []  # dict(kind, text, code_start_line, name, anon, defn)
    for k, a, b, anon in chunks:
        if k != 'entity':
            continue
        m = mask[a:b]
        lead = len(m) - len(m.lstrip())
        code = m[lead:]
        line = text.count('\n', 0, a + lead) + 1
        # header = code up to first '{' or ';' or '=' at paren depth 0
        depth = 0
        cut = len(code)
        for i, c in enumerate(code):
            if c == '(':
                depth += 1
            elif c == ')':
                depth -= 1
            elif depth == 0 and c in '{;=':
                cut = i
                break
        hdr = code[:cut]
        hdr_nt = re.sub(r'^\s*template\s*<[^>]*(<[^>]*>[^>]*)*>\s*', '', hdr)
        u = dict(text=text[a:b], mask=m, line=line, anon=anon, hdr=hdr, hdr_nt=hdr_nt, names=set(), kind='func',
                 member=False, declonly=False, template=hdr.lstrip().startswith('template'))
        s = hdr_nt.strip()
        if CLASS_RE.search(s.split('(')[0]) and not re.match(r'^(enum|struct|class|using|constexpr)', s):
            u['member'] = True
            u['kind'] = 'member'
        elif re.match(r'^(enum|struct|class)\b', s):
            u['kind'] = 'type'
            nm = IDENT.findall(re.sub(r'^(enum\s+class|enum\s+struct|enum|struct|class)\s+', '', s))[0]
            u['names'].add(nm)
            if s.startswith('enum'):
                body = code[cut:]
                inner = body[body.index('{') + 1:body.rindex('}')]
                for part in inner.split(','):
                    mm = IDENT.search(part)
                    if mm:
                        u['names'].add(mm.group(0))
        elif s.startswith('using'):
            u['kind'] = 'using'
            u['names'].add(IDENT.findall(s)[-1])
        elif '(' not in s.split('=')[0] and re.search(r'\bconst(expr)?\b', s):
            u['kind'] = 'const'
            u['names'].add(IDENT.findall(s)[-1])
        elif '(' not in s.split('=')[0]:
            u['kind'] = 'var'
            u['names'].add(IDENT.findall(s.split('=')[0])[-1])
        else:
            nm = IDENT.findall(s.split('(')[0])[-1]
            u['names'].add(nm)
            u['kind'] = 'tfunc' if u['template'] else 'func'
            if not code.rstrip().endswith('}'):
                u['declonly'] = True
        if not anon and not u['declonly']:
            u['member'] = True  # file-scope entity outside an anonymous namespace: keeps its linkage, stays in its home part
        units.append(u)

    # home segment
    for u in units:
        u['home'] = seg_of(u['line'])
    ents = [u for u in units if not u['member']]
    members = [u for u in units if u['member']]
    for u in members:
        u['file'] = u['home']
    # drop declaration-only forward declarations (their definition moves as a whole)
    defs = {n for u in ents if not u['declonly'] for n in u['names']}
    for u in ents:
        if u['declonly']:
            assert u['names'] <= defs, u['names']
    ents = [u for u in ents if not u['declonly']]
    ids = lambda u: set(IDENT.findall(u['mask']))
    for u in units:
        u['ids'] = ids(u)
    name2ent = {}
    for u in ents:
        for n in u['names']:
            name2ent[n] = u
    # placement fixpoint
    for u in ents:
        u['file'] = None  # unknown -> decided from users
        u['hdr_level'] = False
    for u in members:
        pass
    changed = True
    HDR = 'HDR'
    while changed:
        changed = False
        users = collections.defaultdict(set)
        for u in units if False else members + ents:
            if u['member']:
                where = u['file']
            else:
                if u['hdr_level'] and u['kind'] in ('type', 'const', 'using', 'tfunc'):
                    where = HDR
                elif u['hdr_level']:
                    where = 'Internal'
                else:
                    where = u['file']
            if where is None:
                continue
            if where == 'Internal':
                for n in set(IDENT.findall(u['hdr'])):
                    e = name2ent.get(n)
                    if e is not None and e is not u:
                        users[id(e)].add(HDR)
            for n in u['ids']:
                e = name2ent.get(n)
                if e is not None and e is not u:
                    users[id(e)].add(where)
        for u in ents:
            us = users.get(id(u), set())
            if HDR in us or len(us) >= 2:
                hl = True
                fl = None
            elif len(us) == 1:
                hl = False
                fl = next(iter(us))
            else:
                hl = False
                fl = u['home']
            if hl != u['hdr_level'] or fl != u['file']:
                u['hdr_level'], u['file'] = hl, fl
                changed = True
    # hdr-level
    for u in ents:
        if u['hdr_level']:
            assert u['kind'] != 'var', ('shared mutable variable', u['names'])
            assert not u['hdr'].lstrip().startswith('static'), ('shared static function', u['names'])
            u['file'] = None if u['kind'] in ('type', 'const', 'using', 'tfunc') else 'Internal'
    # output
    out = {f: dict(anon=[], mem=[]) for f in FILES}
    hdr_units = []
    decls = []
    for u in units:
        if u['member']:
            out[u['file']]['mem'].append(u)
        elif u['declonly']:
            continue
        elif u['hdr_level'] and u['file'] is None:
            hdr_units.append(u)
        elif u['hdr_level']:
            out[u['file']]['anon'].append(u)  # defined in the Internal file, outside any anonymous namespace
        else:
            out[u['file']]['anon'].append(u)
    # header decls for Internal functions, in order
    internal_defs = [u for u in ents if u['hdr_level'] and u['file'] == 'Internal']
    for u in units:
        if u in internal_defs:
            h = u['hdr'].strip()
            for d in units:
                if d['declonly'] and d['names'] & u['names'] and d is not u:
                    h = d['hdr'].strip()  # the forward declaration carries the default arguments
            if '=' in h:
                u['text'], n = strip_defaults(u['text'])
                print('default arguments moved to the declaration:', sorted(u['names']), n)
            hdr_units.append(dict(text='\n    ' + h + ';\n', fixed=True, kind='decl', line=u['line']))
    hdr_units.sort(key=lambda x: x['line'])

    os.makedirs(outdir, exist_ok=True)
    guard = CFG['guard']; DETAIL = CFG['detail']
    h = [license,
         '// The constants, types and helpers more than one '+PREFIX+'*.cpp part uses: the types, templates and constants\n'
         '// are defined here, the functions are declared here and defined in '+PREFIX+'Internal.cpp. Only\n'
         '// '+PREFIX+'*.cpp include this header.\n\n',
         '#ifndef %s\n#define %s\n\n' % (guard, guard), includes, '\nnamespace ' + DETAIL + '\n{']
    for u in hdr_units:
        if u.get('fixed'):
            h.append(u['text'])
        else:
            h.append(u['text'])
    h.append('\n}\n\nusing namespace ' + DETAIL + ';\n\n#endif\n')
    open(os.path.join(outdir, PREFIX + 'Internal.h'), 'w').write(''.join(h))

    report = []
    for f in FILES:
        o = out[f]
        if not o['anon'] and not o['mem']:
            continue
        parts = [license, '#include "' + PREFIX + 'Internal.h"\n']
        if f == 'Internal':
            body_anon = [u for u in o['anon'] if u['hdr_level']]
            body_loc = [u for u in o['anon'] if not u['hdr_level']]
        else:
            body_anon, body_loc = [], o['anon']
        if body_loc:
            parts.append('\nnamespace\n{')
            for u in body_loc:
                parts.append(u['text'])
            parts.append('\n}\n')
        if body_anon:
            parts.append('\nnamespace ' + DETAIL + '\n{')
        for u in body_anon:
            parts.append(u['text'])
        if body_anon:
            parts.append('\n}\n')
        for u in o['mem']:
            parts.append(u['text'])
        s = ''.join(parts)
        if not s.endswith('\n'):
            s += '\n'
        open(os.path.join(outdir, fname(f)), 'w').write(s)
        report.append((fname(f), s.count('\n'), len(o['mem']), len(o['anon'])))
    for r in report:
        print('%-34s %6d lines  %3d members  %3d helpers' % r)
    print('header units:', len(hdr_units), ' internal defs:', len(internal_defs))
    if '--report' in sys.argv:
        for u in ents:
            print(u['line'], sorted(u['names'])[:2], u['kind'], 'HDR' if u['hdr_level'] and u['file'] is None else ('INTERNAL' if u['hdr_level'] else u['file']), 'home=' + u['home'])


main()
