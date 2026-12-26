"""tick.py WAVE_DIR FIRST_KEY_SECOND_EPOCH: world update diff (tick.txt, one `server info` about every 5 s, a reading without an answer left out: median, p95, max of every second sample, 10 s apart) and host load from the first key's
start; the world updates of each 60 s window (`bots perf` bot_mgr_update calls) from perf.txt."""
import sys, re, statistics as S, datetime
d, t0 = sys.argv[1], int(sys.argv[2])
def pct(v, q): v = sorted(v); return v[min(len(v) - 1, int(q * len(v)))]
s = [l.split() for l in open(d + "/tick.txt") if len(l.split()) == 3]
s = [(int(a), float(b), float(c)) for a, b, c in s if int(a) >= t0]
for name, v in (("every 10 s", s[::2]), ("every sample (5 s)", s)):
    x = [b for _, b, _ in v]
    print(f"update diff ms, {name}: n {len(x)} median {S.median(x):.0f} p95 {pct(x, .95):.0f} max {max(x):.0f}")
l = [c for _, _, c in s]
print(f"host load: median {S.median(l):.0f} p95 {pct(l, .95):.0f} max {max(l):.0f}")
print("world updates per window (bot_mgr_update calls), second of the first key at the window's end, median diff and load in it:")
prev = None
for line in open(d + '/perf.txt'):
    m = re.match(r'(\d+) BOTPERF bot_mgr_update .*window_s=(\d+) calls=(\d+)', line)
    if m:
        e, w, n = int(m[1]), int(m[2]), int(m[3])
        inw = [b for a, b, _ in s if e - w < a <= e]; lw = [c for a, _, c in s if e - w < a <= e]
        print(f"  {datetime.datetime.fromtimestamp(e):%H:%M:%S} to second {e - t0:5d}: {n:6d} updates" + (f" | diff median {S.median(inw):.0f} max {max(inw):.0f} ms | load {S.median(lw):.0f}" if inw else ""))
