"""make_stage.py VT_SENTINEL VW_DIR OUTDIR: round one (parties oa to og before Sentinel of Winter, qa to qn on the stairs before the Grizzled Warbringers) and round two (ph to pn before Sentinel of Winter, whose
Raging Squalls are paused). Sentinel parties are i1903vt's sentinel.stage, stairs parties the parties a to g of i1903vw's vwr1 and vwr2."""
import re, sys
def parties(path):
    s = re.sub(r'(?m)^#.*\n', '', open(path).read()); s = s[s.index('bot '):]
    ends = [m.end() for m in re.finditer(r'(?m)^party .*\n(?:  .*\n?)+', s)]
    return [s[a:b].strip('\n') + '\n' for a, b in zip([0] + ends, ends)]
def rename(p, new):
    names = re.search(r'(?m)^party (\S+)', p)[1].split(',')
    for n in names:
        base = next(b for b in ('Morvik', 'Mabreda', 'Menvar', 'Mogrun', 'Mirelda', 'Lelflelfl', 'Zorshosor', 'Vloshorm', 'Shaebraet', 'Thianum', n[:-2]) if n.startswith(b))
        p = re.sub(rf'\b{n}\b', base + new, p)
    return re.sub(r'(?m)^(\s*keystone \d+) \d+', r'\1 21', p)
S = parties(sys.argv[1]); T = [p for r in (1, 2) for p in parties(f'{sys.argv[2]}/vwr{r}.stage') if re.search(r'(?m)^party \w+[a-g],', p)]
assert len(S) == 14 and len(T) == 14, (len(S), len(T))
one = [rename(S[i], 'o' + 'abcdefg'[n]) for n, i in enumerate((0, 1, 2, 3, 7, 8, 9))] + [rename(p, 'q' + 'abcdefghijklmn'[n]) for n, p in enumerate(T)]
two = [rename(S[i], 'p' + 'hijklmn'[n]) for n, i in enumerate((4, 5, 6, 10, 11, 12, 13))]
for name, v in (('one', one), ('two', two)):
    text = f'# round {name}: readers/make_stage.py.\n\n' + '\n'.join(v); open(f'{sys.argv[3]}/{name}.stage', 'w').write(text)
    b = re.findall(r'(?m)^bot (\w+)', text); print(name, len(v), 'parties', len(b), 'bots', len(set(b)), 'different; letter thrice:', [x for x in b if re.search(r'(.)\1\1', x.lower())])
    for p in v: print('  ', re.search(r'(?m)^party (\S+)', p)[1], re.search(r'keystone_route (\S+)', p)[1], re.search(r'keystone \d+ \d+', p)[0] if re.search(r'keystone \d+ \d+', p) else '-', re.search(r'cleared (\S+)', p)[1], re.search(r'pulls_done (\d+)', p)[1])
