"""60 s at the Hunt Table: four bots of both factions within 5 yd, hurt, the monk with Xuen. usage: drive_table.py <slice> <suffix>"""
import subprocess, sys, time
ROOT = '/home/accoleon/wowmidnight/'
def console(line):
    r = subprocess.run([ROOT + 'tools/observe/observe', sys.argv[1], 'console', line], capture_output=True, text=True, cwd=ROOT)
    return (r.stdout + r.stderr).strip()
bots = [s + sys.argv[2] for s in ('Tablea', 'Tableb', 'Tablec', 'Tabled')]
for i, b in enumerate(bots): console(f'bots teleport {b} {8628 + i % 2 * 2} {-4921 + i // 2 * 2} 18.71 0')
time.sleep(4)
start = time.time()
print('start ms', int(start * 1000))
for round_ in range(3):
    for b in bots: print(console(f'bots hurt {b} 20 3')[:110])
    print(console(f'bots cast {bots[3]} 123904')[:110])
    while time.time() < start + 20 * (round_ + 1): time.sleep(1)
print('end ms', int(time.time() * 1000))
for b in bots: print(console(f'bots position {b}')[:160])
