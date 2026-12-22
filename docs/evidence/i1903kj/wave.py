#!/usr/bin/env python3
"""wave.py LETTER OUT [builds]: one wave of The Hoardmonger's first pulls: twelve +24 parties (suffixes LETTERa..LETTERl), with `builds` three more whose
Restoration carries the logged Farseer, Downpour and Flow of the Tides builds. Each party is staged from ../i1903ea/den-key24.stage or den-key24-*.stage, put at the boss (six offerings gathered) once its keystone runs, and logged out by its
own stage file when its first pull has ended. The clock and every answer go to OUT/wave.txt. Run from the repository root."""
import concurrent.futures, glob, os, re, sqlite3, subprocess, sys, threading, time
S = "i1903kj"; L = f"stacks/active/{S}/logs/worldserver"; D = os.path.abspath(f"stacks/active/{S}/tree/docs/evidence")
N = ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax")
letter, out = sys.argv[1], os.path.abspath(sys.argv[2]); os.makedirs(out, exist_ok=True)
BUILDS = dict(m="farseer", n="downpour", o="flow") if len(sys.argv) > 3 else {}
ALL = [letter + c for c in "abcdefghijkl" + "".join(BUILDS)]; log = open(out + "/wave.txt", "a"); lock = threading.Lock(); stager = threading.Lock()


def say(*a):
    with lock: print(time.strftime("%H:%M:%S"), *a, file=log, flush=True)


def run(*a, t=900):
    r = subprocess.run(a, capture_output=True, text=True, timeout=t); return r.returncode, r.stdout + r.stderr


def names(s):
    """the staged names: a base name is cut to its twelve letters with the suffix on"""
    return [n[:12 - len(s)] + s for n in N]


def stage(s):
    with stager: rc, o = run("nice", "-n", "10", "./stack.sh", "stage", S, f"{D}/i1903kj/den-key24-{BUILDS[s[1]]}.stage" if s[1] in BUILDS else f"{D}/i1903ea/den-key24.stage", "--suffix", s)
    open(f"{out}/stage-{s}.txt", "w").write(o); say(s, "staged rc", rc)


def running(s):
    r = re.compile(rf"Bot '[A-Za-z]+{s}' keystone: .* running")
    return any(r.search(x) for f in glob.glob(L + "/Bots*.log*") if os.path.getmtime(f) > T0 for x in open(f, errors="replace"))


def ended():
    c = sqlite3.connect(f"file:{L}/bots-events.sqlite?mode=ro", uri=True, timeout=30)
    r = c.execute("select e.id,e.result,e.opened_ms,e.ended_ms,(select group_concat(name) from encounter_player where encounter=e.id) from encounter e "
                  "where name='The Hoardmonger' and run_id=(select max(run_id) from encounter) and ended_ms is not null").fetchall(); c.close(); return r


T0 = time.time(); old = open(log.name).read(); say("wave", letter, "starts")
# a second start of the same wave takes up what the first left: a party staged is not staged again, one placed is not placed again
fight = {s for s in ALL if re.search(rf" {s} atboss (?!.*FAILED)", old) and not re.search(rf" {s} first pull", old)}
left = {s for s in ALL if not re.search(rf" {s} atboss (?!.*FAILED)", old)}
if old: T0 -= 3600
START = time.time()
# the stager takes one file at a time
pool = concurrent.futures.ThreadPoolExecutor(1); jobs = [pool.submit(stage, s) for s in ALL if f" {s} staged rc 0" not in old]
while (left or fight) and time.time() - START < 3000:
    for s in sorted(left):
        if not running(s): continue
        rc, o = run("tools/observe/observe", S, "console", f"bots atboss {names(s)[0]} 10 6 3207"); a = re.findall(r"atboss.*", o)
        say(s, a[-1][:160] if a else o[-160:].strip())
        if a and "FAILED" not in a[-1]: left.discard(s); fight.add(s)
    try: E = ended()
    except sqlite3.Error as x: say("read", x); E = []
    for i, res, a, b, who in E:
        for s in [s for s in fight if who and any(n.endswith(s) for n in who.split(","))]:
            fight.discard(s); say(s, "first pull", res, round((b - a) / 1000, 1), "s, encounter", i)
            f = f"{out}/logout-{s}.stage"; open(f, "w").write("".join(f".bots logout {n}\n" for n in names(s)))
            with stager: rc, o = run("./stack.sh", "stage", S, f)
            say(s, "logout rc", rc, "" if not rc else o[-200:])
    run("tools/observe/observe", S, "wait", "--for", "4")
say("wave", letter, "over; not placed", sorted(left), "still fighting", sorted(fight))
