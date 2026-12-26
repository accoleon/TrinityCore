"""keys.py ARCHIVE: per key result, seconds with penalty, deaths and forces to second CUT, each boss pull's begin-end."""
from common import *
import json
for k, (label, run, inst, start, end) in KEYS.items():
    result, elapsed, forces = c.execute("select result,elapsed_ms,forces from keystone_run where id=?", (k,)).fetchone()
    died = rows(k, "death", "died", hi=start + CUT * 1000)
    if forces is None:
        f = rows(k, "run", "keystone_forces")
        forces = next((v for x in ("count", "forces", "total") for v in [f[-1][2].get(x) if f else None] if v is not None), "?")
    if not elapsed or elapsed > CUT * 1000:
        result = None
    boss = [f"{n} {sec(k, a):.0f}-{sec(k, b):.0f} {r}" for n, a, b, r in c.execute("select name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms between ? and ? and ended_ms<=? order by opened_ms", (run, inst, start, start + CUT * 1000, start + CUT * 1000))]
    print(f"{label} {ROUTE[k]} +21 {result or 'not finished at %d s' % CUT} {elapsed / 1000 if elapsed and elapsed <= CUT * 1000 else '-'} deaths {len(died)} forces {forces} | {'; '.join(boss)}")
