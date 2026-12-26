"""pause.py BOTS_LOG ARCHIVE PID OUT [END_SEC]: stops the worldserver process PID for 1.0 to 1.5 s as a Poison Spear Volley 1246986 is cast, at a time of the cast, the throw or the flight that turns over from pause to
pause, 5 s apart at least and until END_SEC of the first key. One line a pause: when it began (epoch), its length and the time since the cast began."""
import sys, os, time, signal, sqlite3, itertools
log, db, pid, out = sys.argv[1], sys.argv[2], int(sys.argv[3]), open(sys.argv[4], 'a', buffering=1); end = float(sys.argv[5]) if len(sys.argv) > 5 else 165
plan = itertools.cycle([(1.3, 1.2), (2.2, 1.3), (0.6, 1.5), (1.7, 1.4), (2.6, 1.0)])
f = open(log, errors='replace'); f.seek(0, 2); last = start = 0
while True:
    if not start:
        try: start = (sqlite3.connect(f'file:{db}?mode=ro', uri=True, timeout=5).execute('select min(started_ms) from keystone_run').fetchone()[0] or 0) / 1000
        except sqlite3.Error: pass
    if start and time.time() - start > end: break
    line = f.readline()
    if not line:
        if os.path.exists(log) and os.stat(log).st_ino != os.fstat(f.fileno()).st_ino: f = open(log, errors='replace')
        time.sleep(0.02); continue
    if 'cast_spots snapshot' not in line or 'casts 1246986' not in line or time.time() - last < 5: continue
    at, long = next(plan); t = time.time(); time.sleep(at); b = time.time()
    os.kill(pid, signal.SIGSTOP)
    try: time.sleep(long)
    finally: os.kill(pid, signal.SIGCONT)
    last = time.time(); print(f'{b:.3f} {last - b:.2f} {b - t:.2f} key second {b - start:.1f}', file=out)
