"""Builds run 49's roster: run 42's wing1-hero.stage (Hero upgrade track) under a fresh suffix, with the Balance druid
Hrdruid seat taken by an Unholy death knight (the roster has none) wearing the stage library's raid finder Unholy p50
gear, each Champion track bonus (12834-12846) replaced by its Hero track step (12842-12854) as run 42's hero() does.
usage: python3 -I make_stage.py <wing1-hero.stage> <deathknight-unholy.p50.stage> <out.stage> <suffix>"""
import re, sys
src, dk, out, suf = sys.argv[1:5]
def hero(l):
    return re.sub(r'\b(128(3[4-9]|4[0-6]))\b', lambda m: str(int(m.group(1)) + 8), l)
lines = [re.sub(r'\b([A-Z][a-z]+)hq\b', r'\1' + suf, l) for l in open(src).read().splitlines() if not l.startswith('#')]
gear = []
on = False
for l in open(dk).read().splitlines():
    if l.strip() == 'gear':
        on = True
        continue
    if on and l.startswith('    ') and '=' in l:
        gear.append('    ' + hero(l.strip()))
    elif on and l.strip():
        on = False
dkblock = [f'bot Morgren{suf} human male deathknight unholy', '  spec unholy', '  gear'] + gear
res, skip = [], False
for l in lines:
    if l.startswith('bot Hrdruid' + suf):
        res += dkblock
        skip = True
        continue
    if skip and (l.startswith('bot ') or not l.strip()):
        skip = False
    if not skip:
        res.append(l)
head = [f'# Run 49: run 42 wing1-hero.stage roster under the suffix {suf} (Hero upgrade track); the Balance druid seat Hrdruid is an',
        '# Unholy death knight (stage library raid finder Unholy p50 gear, Champion track bonuses stepped to Hero).']
open(out, 'w').write('\n'.join(head + res) + '\n')
