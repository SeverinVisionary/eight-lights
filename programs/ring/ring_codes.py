#!/usr/bin/env python3
"""ring_codes.py     run in this folder.  The five stored closed codes for the ring of eight (five_codes.txt, positions 1..8 around the ring).
1. Each word is a closed code: 256 flips, every setting once, back at the start, every flip next to the one before it on the ring, the first
   next to the last one too.  A word with two neighbouring flips exchanged must be refused.
2. No two are the same up to rotation and reflection of the ring, the starting point and the direction.
3. Each gives a round trip through the cube-connected cycle of dimension 8 (2048 places) that visits its rings one after the other
   (Bultena and Ruskey 1996); the trip is built and checked.
4. almost_closed.txt: for three graphs without a closed code a tour in which only the last flip and the first one are not joined.
Exit 0 and `RING OK` only if everything holds."""
import sys
W = [[int(c) - 1 for c in l.split()] for l in open("five_codes.txt")]; ok = len(W) == 5
def closed(w):
    x, met = 0, set()
    for i, d in enumerate(w):
        if (d - w[i - 1]) % 8 not in (1, 7): return False                     # i = 0 compares the first flip with the last one
        met.add(x); x ^= 1 << d
    return len(w) == 256 == len(met) and x == 0
def least(w):
    best = None
    for u in (w, w[::-1]):
        for s in (1, -1):
            for r in range(8):
                t = [(s * d + r) % 8 for d in u]
                for k in range(256):
                    if t[k] == 0 and (best is None or t[k:k + 8] <= best[:8]):
                        c = t[k:] + t[:k]
                        if best is None or c < best: best = c
    return tuple(best)
def trip(w):                                                                  # at setting x: arrive at place w[i-1], go once around, leave at w[i]
    x, T = 0, []
    for i, d in enumerate(w):
        p = w[i - 1]; s = -1 if (d - p) % 8 == 1 else 1
        T += [((p + s * k) % 8, x) for k in range(8)]; x ^= 1 << d
    step = lambda a, b: a[1] == b[1] and (a[0] - b[0]) % 8 in (1, 7) or a[0] == b[0] and a[1] ^ b[1] == 1 << a[0]
    return len(T) == 2048 == len(set(T)) and all(step(T[i - 1], T[i]) for i in range(2048))
for i, w in enumerate(W):
    a, b, c = closed(w), not closed(w[:99] + [w[100], w[99]] + w[101:]), trip(w); ok &= a and b and c
    print(f"word {i + 1}: closed code {a}, damaged word refused {b}, trip through 2048 places {c}, flips per position {[w.count(d) for d in range(8)]}")
n = len({least(w) for w in W}); ok &= n == 5; print(n, "different words up to symmetry")
import gzip
G = {l.split()[0]: {frozenset(map(int, e.split("-"))) for e in l.split()[1].split(",")} for l in gzip.open("../graphs.txt.gz", "rt") if l.rstrip().endswith("cycle=no")}
for l in open("almost_closed.txt"):
    if l[0] == "#": continue
    g, w = l.split(); w = [int(c) for c in w]; x, met = 0, set()
    for d in w: met.add(x); x ^= 1 << d
    good = len(w) == 256 == len(met) and x == 0 and [i for i in range(256) if {w[i - 1], w[i]} not in G[g]] == [0]; ok &= good
    print(f"{g}: closed but for the pair (last flip, first flip): {good}")
print("RING OK" if ok else "RING WRONG"); sys.exit(not ok)
