"""pause.py BOTS_LOG PID OUT STOPFILE: as a Raging Squall 1235623 begins, stops the worldserver process PID four times for 0.4 s, 0.3 s apart, so that its updates come 0.4 s apart during the cast. One line a pause: when it
began (epoch), its length and the time since the cast's line."""
import sys, os, time, signal
log, pid, out, stop = sys.argv[1], int(sys.argv[2]), open(sys.argv[3], 'a', buffering=1), sys.argv[4]
f = open(log, errors='replace'); f.seek(0, 2)
while not os.path.exists(stop):
    line = f.readline()
    if not line:
        if os.path.exists(log) and os.stat(log).st_ino != os.fstat(f.fileno()).st_ino: f = open(log, errors='replace')
        time.sleep(0.01); continue
    if 'cast_spots snapshot' not in line or 'casts 1235623' not in line: continue
    t = time.time()
    for n in range(4):
        b = time.time(); os.kill(pid, signal.SIGSTOP)
        try: time.sleep(0.4)
        finally: os.kill(pid, signal.SIGCONT)
        print(f'{b:.3f} {time.time() - b:.2f} {b - t:.2f}', file=out); time.sleep(0.3)
    f.seek(0, 2)
