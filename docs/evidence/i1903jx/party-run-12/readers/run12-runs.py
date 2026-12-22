"""run12-runs.py TABLE.txt...: one markdown table of runs from table.py outputs, per level the median and each party's value (va..vf / wa..wf)."""
import sys, re, statistics as st
runs = {}
for f in sys.argv[1:]:
    t = open(f).read(); name = re.search(r'== (run\d+)', t).group(1); sec = {}; party = {}
    a = t.split('seconds per party')[1].split('\n')[2:14]
    for l in a:
        c = [x.strip() for x in l.split('|')]; sec[c[0]] = c[1:]
    b = t.split(': per party\n')[1].split('\n')[1:13]
    for l in b:
        c = [x.strip() for x in l.split('|')]; party[c[0]] = c[1:]
    runs[name] = (sec, party)
def cell(vals):
    n = [float(v) for v in vals if re.fullmatch(r'\d+(\.\d+)?', v)]
    return ('%g: ' % round(st.median(n)) if n else '') + ' '.join(vals)
def rows(p):
    return [
      ('Hoardmonger pulled, s', lambda s, q: q[3].split(' / ')[0]), ('Hoardmonger killed on pull', lambda s, q: q[3].split(' / ')[1]),
      ('Sentinel killed on pull (s from the key start)', lambda s, q: q[4].split(' / ')[1]),
      ('Nalorakk pulls / least health left %', lambda s, q: q[5]),
      ('Hoardmonger kill time, s', lambda s, q: s[0]), ('its death to Sentinel pull, s', lambda s, q: s[1]), ('Sentinel kill time, s', lambda s, q: s[2]), ('its death to Nalorakk pull, s', lambda s, q: s[3]),
      ('forces (729 needed)', lambda s, q: q[6]), ('deaths', lambda s, q: q[7]), ('wipes', lambda s, q: q[8])]
for lv, pre in ((20, 'v'), (24, 'w')):
    print('\n| +%d | %s |\n|%s' % (lv, ' | '.join(runs), '---|' * (len(runs) + 1)))
    for label, f in rows(pre):
        print('| %s | %s |' % (label, ' | '.join(cell([f(s[pre + x], p[pre + x]) for x in 'abcdef']) for s, p in runs.values())))
