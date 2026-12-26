"""pvalue.py K N K0 N0: one-sided Fisher p that K plays of N with an event come from the rate of K0 of N0; for counts of deaths the conditional binomial."""
import sys
from math import comb
a, n, b, m = map(int, sys.argv[1:5]); k = a + b
print('plays with a death: Fisher one-sided p %.3f' % (sum(comb(n, x) * comb(m, k - x) for x in range(a + 1) if k - x <= m) / comb(n + m, k)))
r = n / (n + m); print('deaths: conditional binomial p %.3f' % sum(comb(k, i) * r ** i * (1 - r) ** (k - i) for i in range(a + 1)))
