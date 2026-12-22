"""route_clock.py: ../i1903fp/route_clock.py with the party damage of effect.txt: Feral +5 / +10 percent at 24 percent of the party is x1.0125 / x1.025.
route pull 12. x1.002 the hold for a far larger stand (ahead_sim.txt), x1.005 with the major 2.5 s earlier (hold_sim.txt), x1.05 and x1.15 for scale.
Reads /tmp/fp/fisrc = `git archive 7a83c587669` of docs/evidence/{i1903fi,i1903dt}, sql/updates/characters/master/2026_12_21_01_characters_bot_gather_incoming.sql and
src/server/game/Bots/BotGatherProjection.h, its library built by its build.sh with /tmp/fi replaced by /tmp/fp/fi (that slice still changes; the commit is fixed), and slice/i1903ex's overlap_sim.py."""
import re, sys
from pathlib import Path
D = Path("/tmp/fp/fisrc/docs/evidence/i1903fi")
sys.path.insert(0, str(D)); sys.dont_write_bytecode = True
src = (D / "clock.py").read_text(); head, tail = src.split("for name, ver, heals, ov in", 1)
g = {"__file__": str(D / "clock.py"), "__name__": "clock"}; head = head.replace("cwd=HERE", f"cwd={str(Path(__file__).resolve().parent.parent / "i1903fp")!r}"); exec(compile(head, "clock", "exec"), g)
X, M, st = g["X"], g["M"], g["st"]
for ov, nm in ((0, "slice/i1903fi"), (1, "with the overlap of slice/i1903ex")):
    for f in (1.0, 1.0125, 1.025, 1.05):
        R = []; g["VER"] = "new"
        for i, m in enumerate(M):
            m = dict(m, d1=m["d1"] * f, heal=(204, 245, 290)[i % 3] * 1e3); R.append(X.play(m, "new", ov, 1, ahead=2)[0])
        R.sort(); print(f"{nm:36s} damage x{f:.3f}: route pull 12 dead, median {st.median(R):.0f} s, mean {st.mean(R):.0f} (tenth {R[10]:.0f}, nine tenths {R[89]:.0f})")
