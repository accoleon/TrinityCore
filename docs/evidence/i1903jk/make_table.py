#!/usr/bin/env python3
"""make_table.py TREE SIMC_DIR PROBE.json OUT.md : one row per entry that i1903el could not read in a log, that no aura type or script
handles, or that i1903el, dp, dr, ds or ei changed: tooltip with the client data's values, SimulationCraft, our code, the measurement.
Measurements: proof.json (id -> [result, text]) first, then fight-table.txt, then the probe's changed numbers."""
import collections as C, glob, json, os, re, subprocess, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
import wowdb2
TREE, SIMC, PROBE, OUT = sys.argv[1:5]; EV = TREE + '/docs/evidence/'; HERE = EV + 'i1903jk/'
D = "/home/accoleon/wowmidnight/data/dbc/enUS"
S = wowdb2.open_table("Spell", directory=D); E = {}
for x in wowdb2.open_table("SpellEffect", directory=D).records:
    if x.get("DifficultyID") == 0: E.setdefault(x.parent_id, {})[x.get("EffectIndex")] = x
def tip(i, n=230):
    try: r = S.id(i); s = r.get("Field3") or r.get("Field2") or ''
    except Exception: return ''
    s = re.sub(r'\|c[0-9a-fA-F]{8}|\|r|\r|\n|\$@spell(icon|name|desc)\d+|\|T.*?\|t', ' ', s)
    def v(m):
        e = E.get(int(m[1] or i), {}).get(int(m[3]) - 1); return f"{abs(e.get('EffectBasePoints')):g}" if e else m[0]
    s = re.sub(r'\s+', ' ', re.sub(r'\$(\d*)([sSmMwo])(\d)', v, s)).strip().replace('|', '/')
    if not s:
        s = 'no text; ' + ', '.join(f"effect {k + 1}: aura {e.get('EffectAura')}, {e.get('EffectBasePoints'):g}" for k, e in sorted(E.get(i, {}).items())[:5])
    return s if len(s) <= n else s[:n].rsplit(' ', 1)[0] + ' ...'
SPECS = dict(Feral=('Tuflashor', 'sc_druid'), Brewmaster=('Viadok', 'sc_monk'), Restoration=('Kukokarn', 'sc_shaman'), Arms=('Tretrarreis', 'sc_warrior'), Outlaw=('Saedragliax', 'sc_rogue'))
sim = {f: open(f'{SIMC}/{f}.cpp', errors='replace').read().split('\n') for _, f in SPECS.values()}
def simc(f, name):
    L = sim[f]; key = re.sub(r"[^a-z0-9]+", "_", name.lower().replace("'", "")).strip('_')
    use = [n for n, l in enumerate(L, 1) if re.search(r'\b' + re.escape(key) + r'\b', l) and not re.search(r'player_talent_t|spell_data_t\s*\*|find_talent_spell|= (ST|CT|HT|SpT)\(', l)]
    return f"{f}.cpp:{','.join(map(str, use[:2]))}" if use else ('listed, no use (core effects)' if any(f'"{name}"' in l for l in L) else 'none')
cpp = {p: open(p, errors='replace').read().split('\n') for p in glob.glob(TREE + '/src/server/scripts/Spells/*.cpp') + glob.glob(TREE + '/src/server/game/Spells/**/*.cpp', recursive=True) + [TREE + '/src/server/game/Entities/Unit/Unit.cpp']}
idx = C.defaultdict(list)
for p, L in cpp.items():
    for n, l in enumerate(L, 1):
        for m in set(re.findall(r'\b\d{4,7}\b', l)): idx[int(m)].append((p, n, l))
sql = C.defaultdict(set)
for p in glob.glob(TREE + '/sql/updates/world/master/*.sql'):
    t = open(p, errors='replace').read()
    if 'spell_proc' in t:
        for m in re.findall(r"^\(\s*(\d{4,7}),", t, re.M): sql[int(m)].add(os.path.basename(p))
def code(i):
    c = idx.get(i, []); named = [x for x in c if x[0].endswith(('.cpp',))]
    named.sort(key=lambda x: (not re.match(r'\s*//\s*%d\b' % i, x[2]), 'constexpr' in x[2] or re.search(r'=\s*%d\s*,' % i, x[2]) is not None, not x[2].lstrip().startswith('//')))
    if named: p, n, _ = named[0]; return f"{os.path.basename(p)}:{n}"
    if sql.get(i): return 'spell_proc row, ' + sorted(sql[i])[-1]
    return 'core effect handlers'
probe = {}
for r in json.load(open(PROBE)):
    got = [g for e in r['effects'] for g in e['got']]; probe.setdefault((r['bot'][:-1], r['spell']), (r, got))
fight = {}
for l in open(HERE + 'fight-table.txt'):
    m = re.match(r'(\d+) (\w+) (\d) \| (.*?) \| (shown|not shown|no data) \| (.*)', l)
    if m: fight[int(m[1])] = (m[5], m[4], m[6].split(' w2:')[0].split(' w3:')[0])
proof = json.load(open(HERE + 'proof.json'))
changed = C.defaultdict(set)
for b in ('dp', 'dr', 'ds', 'ei'):
    for i in map(int, re.findall(r'\b\d{4,7}\b', open(EV + f'i1903{b}/README.md').read())): changed[i].add('i1903' + b)
spec, rows, out, count = None, C.defaultdict(list), [], {}
for l in open(EV + 'i1903el/README.md'):
    if m := re.match(r'### (\w+)', l): spec = m[1] if m[1] in SPECS else None; continue
    c = [x.strip() for x in l.strip().strip('|').split(' | ')]
    if not spec or len(c) < 3 or c[0] in ('entry', '---') or l.startswith('|---'): continue
    ids = [int(x) for x in re.findall(r'\b\d{4,7}\b', c[0])]
    if not ids: continue
    if c[1] == 'matches' and not (set(ids) & set(changed)) and not any(str(i) in proof for i in ids): continue
    rows[spec].append((re.sub(r'\s*\b\d{4,7}\b.*', '', c[0]).strip(), ids, c))
order = ['proven', 'corrected here', 'cannot act', 'unproven']
for spec, (bot, f) in SPECS.items():
    out += [f'## {spec}', '', '| entry | tooltip, client data values | SimulationCraft | our code | expected and measured | result |', '|---|---|---|---|---|---|']; n = C.Counter()
    for name, ids, c in rows[spec]:
        i = ids[0]; key = next((str(x) for x in ids if str(x) in proof), None); fk = next((x for x in ids if x in fight), None); pk = next(((bot, x) for x in ids if (bot, x) in probe), None)
        if key: res, txt = proof[key]
        elif fk and fight[fk][0] == 'shown': res, txt = 'proven', f"fight, {fight[fk][1]}: with/without {fight[fk][2]}"
        elif pk and probe[pk][1]:
            res = 'proven'; g = probe[pk][1]; r = probe[pk][0]
            amt = ', '.join(sorted({f"{e['amount']:g}" for e in r['effects'] if e['got']})); txt = f"probe, amount {amt}: " + '; '.join(f"{k.replace('spell.', '')} {a:g}/{b:g}" for k, a, b in g[:2]) + (f' and {len(g) - 2} more' if len(g) > 2 else '')
        elif pk and probe[pk][0]['rest']: res = 'proven'; r = probe[pk][0]['rest']; ks = [k for k in r if not re.match(r'spell\.(252159|458101|291354|82245|1253799|325212)\.|aura_type', k)]; txt = 'probe: ' + '; '.join(f"{k.replace('spell.', '')} {r[k][0]:g}/{r[k][1]:g}" for k in ks[:3] if isinstance(r[k][0], (int, float))); res = 'proven' if ks else 'unproven'
        elif c[1].startswith('no effect'): res, txt = 'cannot act', c[2]
        elif c[1] == 'matches': res, txt = 'proven', 'party runs: ' + c[2]
        else: res, txt = 'unproven', c[2]
        n[res] += 1; by = ' '.join(sorted({b for x in ids for b in changed.get(x, ())}))
        out.append(f"| {name} {i} | {tip(i)} | {simc(f, name)} | {code(i)} | {txt.replace('|', '/')} | {res}{' (changed by ' + by + ')' if by else ''} |")
    count[spec] = n; out.append('')
head = ['# Every entry of the five specs: tooltip, SimulationCraft, our code, measurement', '', 'Written by `make_table.py`. with/without means the same bot specification with the talent and with it unlearned.', '', '| spec | entries | ' + ' | '.join(order) + ' |', '|---|---|' + '---|' * len(order)]
head += [f"| {s} | {sum(n.values())} | " + ' | '.join(str(n[o]) for o in order) + ' |' for s, n in count.items()] + ['']
open(OUT, 'w').write('\n'.join(head + out)); print('\n'.join(head[4:]))
for s in rows:
    print(s, 'unproven:', [l.split('|')[1].strip() for l in out[out.index('## ' + s):] if l.endswith(('unproven |',)) or '| unproven' in l][:0])
