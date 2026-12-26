#!/usr/bin/env python3
"""splits.py NAME n EDGES : path-mode cubes (first flip d1, last flip d2), one per orbit of Aut(G) x reversal.
A path has 2^n-1 (odd) flips, so for bipartite G the first and last flip are in the same colour class. Asserts coverage."""
import sys, itertools
name, n, es = sys.argv[1], int(sys.argv[2]), sys.argv[3]
E = {frozenset(map(int, e.split("-"))) for e in es.split(",")}
AUT = [p for p in itertools.permutations(range(n)) if all(frozenset(p[i] for i in e) in E for e in E)]
col = {0: 0}
for _ in range(n):
    for e in E:
        a, b = e
        if a in col: col.setdefault(b, 1 - col[a])
        if b in col: col.setdefault(a, 1 - col[b])
bip = all(col[a] != col[b] for a, b in map(tuple, E))
P = [(a, b) for a in range(n) for b in range(n) if not bip or col[a] == col[b]]
orb = lambda p: {q for g in AUT for q in ((g[p[0]], g[p[1]]), (g[p[1]], g[p[0]]))}
reps = [p for p in P if p == min(orb(p))]
assert set().union(*map(orb, reps)) == set(P)
for a, b in reps: print(name, n, "path", es, f"{a}:{b}")
