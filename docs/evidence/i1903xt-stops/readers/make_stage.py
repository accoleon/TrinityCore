"""make_stage.py ONE_STAGE OUT: 28 parties of the blood route before the pull with two Stormbound Mystics: the blood stairs parties of i1903wo's one.stage in turn, renamed xa to xn and ya to yn."""
import re, sys
s = open(sys.argv[1]).read(); parts = {}
for m in re.finditer(r'(?m)^party (\S+)\n(?:  .*\n?)+', s): parts[m[1].split(',')[0][-2:]] = m
order = sorted(parts.values(), key=lambda m: m.start()); src = {}
for a, m in zip([None] + order, order): src[m[1].split(',')[0][-2:]] = s[s.index('bot ', a.end() if a else 0):m.end()]
logs = [v for k, v in src.items() if k[0] == 'q' and 'keystone_route blood' in v]; assert len(logs) >= 2
out = []
for i in range(28):
    p, new = logs[i % len(logs)], 'xy'[i // 14] + 'abcdefghijklmn'[i % 14]
    for n in re.search(r'(?m)^party (\S+)', p)[1].split(','): p = re.sub(rf'\b{n}\b', n[:-2] + new, p)
    out.append(p.strip('\n') + '\n')
text = '# readers/make_stage.py\n\n' + '\n'.join(out); open(sys.argv[2], 'w').write(text); b = re.findall(r'(?m)^bot (\w+)', text)
print(len(out), 'parties', len(b), 'bots', len(set(b)), 'different', [x for x in b if re.search(r'(.)\1\1', x.lower())], set(re.findall(r'keystone_route \S+|pulls_done \d+|keystone \d+ \d+', text)))
