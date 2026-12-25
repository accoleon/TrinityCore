# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""Watches and saves the set staged at 20:16:59 PST on i1903nd, whose `play` stopped at `verify`: Plan.sample, .watch, .save and .take_down of
tools/mplus-run/play.py in the order of Plan.run, without staging."""
import importlib.machinery, importlib.util, sys, threading
from pathlib import Path
T = Path("/home/accoleon/wowmidnight/tools/mplus-run"); sys.path.insert(0, str(T)); sys.argv[0] = str(T / "mplus-run")
l = importlib.machinery.SourceFileLoader("mplus_run", str(T / "mplus-run")); s = importlib.util.spec_from_loader("mplus_run", l)
m = importlib.util.module_from_spec(s); sys.modules["mplus_run"] = m; l.exec_module(m)
import play as player
dun = m.dungeon("den-of-nalorakk"); SINCE = 1798172219
p = player.Plan(m.ROOT, "i1903nd", dun, "20x15", T / "dungeons/den-of-nalorakk-parties-20.stage", Path("/home/accoleon/wowmidnight-runtime/evidence/i1903nd"),
                40, 200, 1800, True, m.mpc.SPEC_NAMES, reach=None, verify=False)
_, rev = p.shell.run(p.rev()); p.revision = rev.strip().splitlines()[-1]
boot, done = p.boot(), threading.Event()
p.say(f"watching {p.revision}, run {boot}")
t = threading.Thread(target=p.sample, args=(done,), daemon=True); t.start()
state, early = p.watch(SINCE * 1000, boot)
p.clock.sleep(player.AFTER_S); done.set(); t.join()
p.save(dict(slice=p.name, dungeon=dun.key, revision=p.revision, started=SINCE, give_up_s=dun.give_up_s, until_s=None, levels=p.keys, routes=p.routes, keys=state, ended_early=early), SINCE)
if p.crash: p.say_coredumps()
p.must(p.take_down(), 300, "taking the containers down"); p.say(f"saved; early: {early}")
