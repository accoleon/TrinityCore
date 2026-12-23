"""same.py, run beside a copy of ../../i1903ms/readers whose fights.py names a WORK of its own (f_*.pkl linked, base.h = the base commit of this set): the projection of every recorded
gather without a boss, by the base's header and the tree's with the same rows."""
import replay as R
base, tree = R.libs(); J = [f for f in R.F if R.judged(f)]; R.rows(True)
d = [abs(R.project(base, f)[0] - R.project(tree, f)[0]) for f in J]
print(len(J), 'recorded gathers without a boss, both headers with the same rows: largest difference of the chance', max(d))
