"""Split the archived Bots.log set at each staging teleport of a bot and count per segment."""
import re, sys, glob, os, collections
d = sys.argv[1]
files = sorted(glob.glob(os.path.join(d, 'Bots.log.*'))) + [os.path.join(d, 'Bots.log')]
segs = []
cur = None
for f in files:
    for line in open(f, errors='replace'):
        m = re.search(r"Bot '(Vasht\w+)' teleported to \(([\d.]+), ([\d.]+)", line)
        if m:
            cur = {'bot': m.group(1), 'at': f"{m.group(2)},{m.group(3)}", 'file': os.path.basename(f),
                   'ver': collections.Counter(), 'fail': 0, 'ref': collections.Counter(), 'died': 0, 'retreat': 0}
            segs.append(cur); continue
        if not cur:
            continue
        b = cur['bot']
        if f"Bot '{b}'" not in line:
            continue
        v = re.search(r"rotation cast verified: spell (\d+) landed on '(Webwood Spider|Githyiss the Vile)'", line)
        if v: cur['ver'][f"{v.group(1)}>{v.group(2).split()[0]}"] += 1
        if 'verification FAILED' in line: cur['fail'] += 1
        r = re.search(r"rotation spell (\d+) REFUSED by the core: (\w+)", line)
        if r: cur['ref'][f"{r.group(1)}:{r.group(2)}"] += 1
        if f"Bot '{b}' DIED" in line: cur['died'] += 1
        if 'retreats from the fight' in line: cur['retreat'] += 1
for i, s in enumerate(segs):
    print(f"{i:2} {s['bot']:8} {s['file']:30} at {s['at']:16} verified={dict(s['ver'])} failed={s['fail']} refused={dict(s['ref'])} died={s['died']} retreat={s['retreat']}")
