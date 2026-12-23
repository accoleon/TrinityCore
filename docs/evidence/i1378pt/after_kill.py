"""Runs one console line as soon as the Server.log says that the hunter killed its target.
usage: after_kill.py <slice> <bot> <delay s> <console line>"""
import re, subprocess, sys, time
ROOT = '/home/accoleon/wowmidnight/'
SLICE, BOT, DELAY, LINE = sys.argv[1], sys.argv[2], float(sys.argv[3]), sys.argv[4]
log = open(f'{ROOT}stacks/active/{SLICE}/logs/worldserver/Server.log', errors='replace')
log.seek(0, 2)
end = time.time() + 240
while time.time() < end:
    line = log.readline()
    if not line:
        time.sleep(0.1)
    elif re.search(rf'Prey hunt: {BOT} killed its target', line):
        time.sleep(DELAY)
        r = subprocess.run([ROOT + 'tools/observe/observe', SLICE, 'console', LINE], capture_output=True, text=True, cwd=ROOT)
        print(line.strip(), '->', (r.stdout + r.stderr).strip()[-200:])
        sys.exit(0)
sys.exit('no kill seen')
