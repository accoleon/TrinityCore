"""rate.py K0 N0 N1: one-sided chance that none of N1 kills has the event when K0 of N0 had it before (Fisher), and that a rate K0/N0 gives none in N1."""
import sys
from math import comb
k, a, b = map(int, sys.argv[1:4])
print(f"{k} of {a} before, 0 of {b} now: Fisher p {comb(a, k) / comb(a + b, k):.3f}; at the old rate none in {b}: {(1 - k / a) ** b:.3f}")
