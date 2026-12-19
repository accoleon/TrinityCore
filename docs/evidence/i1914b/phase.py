#!/usr/bin/env python3
"""One pool resize phase on a slice: set Bot.AutoLogin.Max in the slice conf, `reload config`, then sample
`server info` about once a second until the online count reaches the target (or the timeout), plus a tail.
Prints one TSV row per sample and a summary (time to target, diff max / p95)."""
import math, re, subprocess, sys, time, datetime as dt

OBSERVE = "/home/accoleon/wowmidnight/tools/observe/observe"
slice_, max_, target, timeout = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
tail = int(sys.argv[5]) if len(sys.argv) > 5 else 10
conf = f"/home/accoleon/wowmidnight/stacks/active/{slice_}/configs/bots.d/bots.conf"
DIFF = re.compile(r"^Update time diff: (\d+)", re.M)
ONLINE = re.compile(r"^Online players: (\d+)", re.M)


def info():
    r = subprocess.run([OBSERVE, slice_, "console", "server info"], capture_output=True, text=True, timeout=30)
    d, o = DIFF.search(r.stdout), ONLINE.search(r.stdout)
    return (int(o.group(1)) if o else None, int(d.group(1)) if d else None)


def pct(v, p):
    s = sorted(v)
    return s[max(0, math.ceil(p / 100 * len(s)) - 1)] if s else None


text = open(conf).read()
text = re.sub(r"^Bot\.AutoLogin\.Max = \d+$", f"Bot.AutoLogin.Max = {max_}", text, flags=re.M)
open(conf, "w").write(text)
before = info()
t0 = time.time()
subprocess.run([OBSERVE, slice_, "console", "reload config"], capture_output=True, text=True, timeout=30)
print(f"# reload at {dt.datetime.fromtimestamp(t0).astimezone().isoformat()} epoch_ms {int(t0 * 1000)}; before {before}")
print("t_s\tonline\tdiff_ms")
rows, reached, end = [], None, None
while True:
    t1 = time.time()
    online, diff = info()
    el = round(t1 - t0, 1)
    rows.append((el, online, diff))
    print(f"{el}\t{online}\t{diff}", flush=True)
    up = target >= (before[0] or 0)
    if reached is None and online is not None and ((online >= target) if up else (online <= target)):
        reached, end = el, el + tail
    if (end is not None and el >= end) or el >= timeout:
        break
    time.sleep(max(0.0, 1.0 - (time.time() - t1)))
diffs = [d for _, _, d in rows if d is not None]
print(f"# target {target} reached at {reached} s; samples {len(diffs)}; diff max {max(diffs)} p95 {pct(diffs, 95)} "
      f"p50 {pct(diffs, 50)} ms; end epoch_ms {int(time.time() * 1000)}")
