#!/usr/bin/env python3
"""wave.py OUT SUFFIX...: one wave at +24. A suffix that begins with n stages the earlier group (../../i1903ea/den-key24.stage), one with m the new group
(../den-meta-key24.stage). Once its keystone runs a party gets `.bots afterboss <tank> 3207` and the reference's 507 s; it is logged out when the Sentinel of
Winter is dead, at its first wipe, or after 900 s. Answers go to OUT/wave.txt. Run from the repository root."""
import json, os, re, sqlite3, subprocess, sys, time
S = "i1903lk"; L = f"stacks/active/{S}/logs/worldserver/bots-events.sqlite"; E = os.path.abspath(f"stacks/active/{S}/tree/docs/evidence")
G = {"n": (E + "/i1903ea/den-key24.stage", ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax")),
     "m": (E + "/i1903lk/den-meta-key24.stage", ("Kedrel", "Braev", "Gelvein", "Gouglor", "Tethou"))}
out, W = os.path.abspath(sys.argv[1]), sys.argv[2:]; os.makedirs(out, exist_ok=True); log = open(out + "/wave.txt", "a"); CAP = 900


def say(*a): print(int(time.time() * 1000), *a, file=log, flush=True)


def run(*a, t=600):
    r = subprocess.run(a, capture_output=True, text=True, timeout=t); return r.returncode, r.stdout + r.stderr


def con(line): return run("tools/observe/observe", S, "console", line)[1]


def names(s): return [n[:12 - len(s)] + s for n in G[s[0]][1]]


def db(q, *a):
    c = sqlite3.connect(f"file:{L}?mode=ro", uri=True, timeout=30)
    try: return c.execute(q, a).fetchall()
    finally: c.close()


for i in range(40):
    m = re.search(r"world_tick .*?max_us=(\d+)", con("bots perf")); say("world_tick max_us", m and m[1])
    if m and int(m[1]) < 200000: break
    run("tools/observe/observe", S, "wait", "--for", "10")
T0 = int(time.time() * 1000); say("start", T0, *W)
for s in W:
    for k in range(3):
        rc, o = run("nice", "-n", "10", "./stack.sh", "stage", S, G[s[0]][0], "--suffix", s); open(f"{out}/stage-{s}.txt", "w").write(o); say(s, "staged rc", rc)
        if not rc: break
wait, live = set(W), {}
while (wait or live) and time.time() * 1000 - T0 < 1500000:
    for s in sorted(wait):
        r = db("select e.t,json_extract(e.payload,'$.instance_id') from event e join bot b on b.guid=e.guid where e.type='keystone' and e.t>? and b.name like ? and json_extract(e.payload,'$.result')='running'", T0, "%" + s)
        if not r: continue
        a = con(f"bots afterboss {names(s)[0]} 3207").replace("\n", " ")
        if "FAILED" in a or f"afterboss {names(s)[0]}: " not in a: say(s, "afterboss", a[-160:]); continue
        con(f"mythicplus timer 507 {names(s)[0]}"); wait.discard(s); live[s] = (int(time.time() * 1000), r[0][1]); say(s, "instance", r[0][1], a[-200:])
    for s, (t, ins) in sorted(live.items()):
        now = int(time.time() * 1000)
        k = db("select result from encounter where instance_id=? and opened_ms>? and name='Sentinel of Winter' and ended_ms>opened_ms", ins, t)
        w = db("select t from event where feature='wipe' and type='wipe' and t>? and guid in (select guid from bot where name like ?)", t + 5000, "%" + s)
        why = "sentinel " + k[0][0] if k else "wipe" if w else "time" if now - t > CAP * 1000 else ""
        if why:
            say(s, "over", why, round((now - t) / 1000)); live.pop(s)
            f = f"{out}/logout-{s}.stage"; open(f, "w").write("".join(f".bots logout {n}\n" for n in names(s))); say(s, "logout rc", run("./stack.sh", "stage", S, f)[0])
    m = re.search(r"diff: *(\d+)", con("server info")); say("diff", m and m[1])
    run("tools/observe/observe", S, "wait", "--for", "4")
say("end", *sorted(wait | set(live))); say("perf", re.findall(r"world_tick .*", con("bots perf")))
