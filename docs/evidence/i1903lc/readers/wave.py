#!/usr/bin/env python3
"""wave.py LETTER OUT: first pulls of Nalorakk of one build: eight +24 parties (suffixes LETTERa..LETTERh) and four +20 (LETTERi..LETTERl) of the earlier group, LETTERm.. +24 of the new one.
Each party is staged from docs/evidence/i1903ea/den-key{24,20}.stage, the new group from docs/evidence/i1903lc/stage/den-meta-key24.stage, put at the boss once its keystone runs, Loa Speaker Nanea's trial before
him is ended by a second placement, and it is logged out once its first pull has ended. The party is placed again until all five stand at the arena. Clock and answers go to OUT/wave.txt. Run from the repository root."""
import concurrent.futures, glob, os, re, sqlite3, subprocess, sys, threading, time
S = "i1903lc"; L = f"stacks/active/{S}/logs/worldserver"; D = os.path.abspath(f"stacks/active/{S}/tree/docs/evidence/i1903lc/stage")
OLD = ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"); NEW = ("Kedrel", "Braev", "Gelvein", "Gouglor", "Tethou")   # suffixes m.. : the new group
EA = os.path.abspath(f"stacks/active/{S}/tree/docs/evidence/i1903ea")
letter, out = sys.argv[1], os.path.abspath(sys.argv[2]); os.makedirs(out, exist_ok=True)
ALL = [letter + c for c in (sys.argv[3] if len(sys.argv) > 3 else "abcdefghijkl")]; log = open(out + "/wave.txt", "a"); lock = threading.Lock(); stager = threading.Lock()


def say(*a):
    with lock: print(time.strftime("%H:%M:%S"), int(time.time()), *a, file=log, flush=True)


def run(*a, t=900):
    r = subprocess.run(a, capture_output=True, text=True, timeout=t); return r.returncode, r.stdout + r.stderr


def con(line): return run("tools/observe/observe", S, "console", line)[1]


def names(s): return [n[:12 - len(s)] + s for n in (NEW if s[1] >= "m" else OLD)]


def stage(s):
    with stager: rc, o = run("nice", "-n", "10", "./stack.sh", "stage", S, f"{D}/den-meta-key24.stage" if s[1] >= "m" else f"{EA}/den-key{24 if s[1] < 'i' else 20}.stage", "--suffix", s)
    open(f"{out}/stage-{s}.txt", "w").write(o); say(s, "staged rc", rc)


def grep(rx, pattern):
    r = re.compile(rx)
    return any(r.search(x) for f in glob.glob(L + "/" + pattern) if os.path.getmtime(f) > T0 for x in open(f, errors="replace"))


def far(s):
    """members not within 130 yd of the arena"""
    f = []
    for n in names(s):
        m = re.search(r"online at \(([0-9.-]+), ([0-9.-]+)", con(f"bots position {n}"))
        if not m or (float(m[1]) - 4992) ** 2 + (float(m[2]) + 4850) ** 2 > 130 ** 2: f.append(n)
    return f


def ended():
    c = sqlite3.connect(f"file:{L}/bots-events.sqlite?mode=ro", uri=True, timeout=30)
    r = c.execute("select e.id,e.result,e.opened_ms,e.ended_ms,(select group_concat(name) from encounter_player where encounter=e.id) from encounter e "
                  "where name='Nalorakk' and run_id=(select max(run_id) from encounter) and ended_ms is not null and ended_ms>opened_ms").fetchall(); c.close(); return r


T0 = time.time(); say("wave", letter, "starts")
left, second, fight, placed = set(ALL), set(), set(), {}
pool = concurrent.futures.ThreadPoolExecutor(1); jobs = [pool.submit(stage, s) for s in ALL if not os.path.exists(f"{out}/stage-{s}.txt")]
while (left or second or fight) and time.time() - T0 < 3300:
    for s in sorted(left):
        if not grep(rf"Bot '[A-Za-z]+{s}' keystone: .* running", "Bots*.log*"): continue
        a = re.findall(r"atboss.*", con(f"bots atboss {names(s)[0]} 13 1 3209"))
        say(s, a[-1][:200] if a else "no answer")
        if a and "FAILED" not in a[-1]: left.discard(s); second.add(s); placed[s] = time.time()
    for s in sorted(second):
        if grep(rf"Nalorakk: engaged by [A-Za-z]+{s}\b", "Server.log"): second.discard(s); fight.add(s); say(s, "engaged before the second placement"); continue
        if time.time() - placed[s] < 12: continue
        a = re.findall(r"atboss.*", con(f"bots atboss {names(s)[0]} 13 1 3209"))
        say(s, "second placement", a[-1][:200] if a else "no answer")
        if a and "Nanea x1" in a[-1]:
            run("tools/observe/observe", S, "wait", "--for", "2")
            if (f := far(s)) and time.time() - placed[s] < 60: say(s, "placed again, far from the arena:", f); continue
            second.discard(s); fight.add(s); say(s, "far from the arena:", far(s))
        elif time.time() - placed[s] > 100: second.discard(s); fight.add(s)
    try: E = ended()
    except sqlite3.Error as x: say("read", x); E = []
    for i, res, a, b, who in E:
        for s in [s for s in fight | second if who and any(n.endswith(s) for n in who.split(","))]:
            fight.discard(s); second.discard(s); say(s, "first pull", res, round((b - a) / 1000, 1), "s, encounter", i)
            f = f"{out}/logout-{s}.stage"; open(f, "w").write("".join(f".bots logout {n}\n" for n in names(s)))
            with stager: rc, o = run("./stack.sh", "stage", S, f)
            say(s, "logout rc", rc, "" if not rc else o[-200:])
    run("tools/observe/observe", S, "wait", "--for", "3")
say("wave", letter, "over; not placed", sorted(left), "still fighting", sorted(fight | second))
