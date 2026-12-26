"""make_stage.py VW_DIR OUT: 22 parties of i1903vw's stages, every key at +21: 8 of log-23351536 (Restoration Shaman) and 8 of log-22980036 at the ridge pack before Sentinel of Winter, 6 on the stairs before the
Grizzled Warbringers (3 of route blood, 3 of log-22980036)."""
import re, sys
PICK = 'bh bi bj dh di dj fi fj  bk bl bm dk dl dm fk fl  ba bb bc bd be bf'.split()
have = {}
for r in '1234':
    s = re.sub(r'(?m)^#.*\n', '', open(f'{sys.argv[1]}/vwr{r}.stage').read()); s = s[s.index('bot '):]
    ends = [m.end() for m in re.finditer(r'^party .*\n(?:  .*\n)+', s, re.M)]
    for a, b in zip([0] + ends, ends): p = s[a:b].strip('\n') + '\n'; have[re.search(r'(?m)^bot \w+(\w\w) ', p)[1]] = re.sub(r'(?m)^(\s*keystone \d+) \d+', r'\1 21', p)
open(sys.argv[2], 'w').write('# 16 parties at the ridge pack beside Sentinel of Winter, 6 on the stairs: readers/make_stage.py.\n\n' + '\n'.join(have[x] for x in PICK))
print(len(PICK), 'parties', len(set(re.findall(r'(?m)^bot (\w+)', open(sys.argv[2]).read()))), 'bots', [(x, re.search(r'keystone_route (\S+)', have[x])[1], re.search(r'keystone \d+ \d+', have[x])[0]) for x in PICK])
