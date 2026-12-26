#!/usr/bin/env -S uv run --quiet --script
# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9", "psutil>=7.2,<8"]
# ///
"""Follows and saves the wave `mplus-run play` staged and stopped watching, with the tool's own watch, sampler and save. watch.py SINCE_S"""
import sys,threading,importlib.machinery,importlib.util
from pathlib import Path
L=importlib.machinery.SourceFileLoader('mprun','/home/accoleon/wowmidnight/tools/mplus-run/mplus-run'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mprun',L)); sys.modules['mprun']=m; L.exec_module(m)
sys.path.insert(0,'/home/accoleon/wowmidnight/tools/mplus-run')
import play
since=float(sys.argv[1]); W=Path('/home/accoleon/wowmidnight-runtime/evidence/i1903on')
dun=m.Dungeon(m.DUNGEONS/'den-of-nalorakk.toml')
p=play.Plan(Path('/home/accoleon/wowmidnight'),'i1903on',dun,None,W/'set.stage',W/'wave',40,200,1800,False,m.mpc.SPEC_NAMES)
p.revision='rev ok: i1903on runs 40d3d6973ca3 (its tree HEAD)'
boot=p.boot(); done=threading.Event(); t=threading.Thread(target=p.sample,args=(done,),daemon=True); t.start()
print('watching',boot,flush=True)
state,early=p.watch(int(since*1000),boot)
p.clock.sleep(play.AFTER_S); done.set(); t.join()
p.save(dict(slice=p.name,dungeon=dun.key,revision=p.revision,started=int(since),give_up_s=dun.give_up_s,until_s=None,levels=p.keys,routes=p.routes,keys=state,ended_early=early,bots_checked=True),since)
p.say(f'saved to {p.out}'); print('early:',early)
