#!/usr/bin/env python3
"""check_codes.py: every graph that graphs.txt.gz lists with a code contains (as a spanning subgraph) a graph of codes.txt whose word is a code.
Each word is walked step by step; words with two flips exchanged, one flip dropped or one flip changed must be refused.  Exit 0 and `CODES OK` if all holds."""
import gzip, sys
def edges(s): return [tuple(map(int, e.split("-"))) for e in s.split(",")]
def code(w, E, closed):
    J = {frozenset(e) for e in E}; x = 0; seen = {0}
    for a, b in zip(w, w[1:]):
        if frozenset((a, b)) not in J: return False
    for i, d in enumerate(w):
        x ^= 1 << d
        if closed and i == 255: return x == 0 and frozenset((w[-1], w[0])) in J and len(seen) == 256 == len(w)
        if x in seen: return False
        seen.add(x)
    return not closed and len(w) == 255 and len(seen) == 256
def order(E):                                                          # vertices so that each one after the first has an earlier neighbour
    A = [[] for _ in range(8)]
    for a, b in E: A[a].append(b); A[b].append(a)
    o = [max(range(8), key=lambda v: len(A[v]))]
    while len(o) < 8: o.append(max((v for v in range(8) if v not in o and any(u in o for u in A[v])), key=lambda v: sum(u in o for u in A[v])))
    return o, [[o.index(u) for u in A[v] if u in o[:i]] for i, v in enumerate(o)], [len(A[v]) for v in o]
def inside(p, G):
    _, back, deg = p; m = []
    def go(i, used):
        if i == 8: return True
        c = 255 & ~used
        for j in back[i]: c &= G[m[j]]
        while c:
            b = c & -c; c ^= b; v = b.bit_length() - 1
            if bin(G[v]).count("1") >= deg[i]:
                m.append(v)
                if go(i + 1, used | b): return True
                m.pop()
        return False
    return go(0, 0)
bad = refused = 0; W = {"path": [], "cycle": []}
for l in open("codes.txt"):
    t = l.split(); E = edges(t[2][6:]); w = [int(c) for c in t[3][5:]]; c = t[1] == "cycle"
    if not code(w, E, c): bad += 1; print("NOT A CODE", t[0], t[1])
    for v in (w[:99] + [w[100], w[99]] + w[101:], w[:50] + w[51:], w[:200] + [(w[200] + 1) % 8] + w[201:]): refused += not code(v, E, c)
    W[t[1]].append(order(E))
    if c: W["path"].append(order(E))                                   # dropping the last flip of a closed code leaves a path code
n = {"path": 0, "cycle": 0}
for l in gzip.open("graphs.txt.gz", "rt"):
    t = l.split(); G = [0] * 8
    for a, b in edges(t[1]): G[a] |= 1 << b; G[b] |= 1 << a
    for m, s in (("path", t[2]), ("cycle", t[3])):
        if s.endswith("=yes"): n[m] += 1; ok = any(inside(p, G) for p in W[m]); bad += not ok
words = sum(1 for l in open("codes.txt"))
print(f"{words} words are codes, {refused} of {3 * words} damaged words refused; graphs with a code: path {n['path']}, cycle {n['cycle']}, each contains a graph with a checked word: {not bad}")
ok = not bad and refused == 3 * words and n == {"path": 11113, "cycle": 11108}; print("CODES OK" if ok else "FAILED"); sys.exit(not ok)
