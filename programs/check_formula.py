#!/usr/bin/env python3
"""check_formula.py FILE.cnf[.xz] cycle|path a-b,c-d,... [d1:d2]     exit 0 and `FORMULA OK` only if every clause is justified.

Q = the cube of dimension n, G = the given graph on 0..n-1 (n = 8, once 9).  second/formula_b.cpp does the same job and was written separately.
A code is a Hamilton cycle of Q, or a Hamilton path of Q starting at 0, whose consecutive flips are edges of G.  Its assignment makes an
edge variable true if the edge is used and, for a path, end variable x true if x is the last vertex.  A clause is justified if every code
satisfies it:
  local   at one cube vertex x: true in every state a code can have there (cycle: two flips joined in G; path: one flip at 0, one flip at the end);
  cut     only positive edges, and Q without them is not connected, so a code uses one of them;
  loop    only negative edges, and they contain a closed loop of fewer than 2^n edges, so a code misses one of them;
  end     some odd vertex is the end / no two are (a path of 2^n - 1 edges from 0 ends at an odd vertex);
  choice  the only clauses that restrict the code: allowed forms below, listed in the output.
     cycle: 0 has the flips a and b, where a-b is a bridge of G.  The flips form a closed walk in G through every vertex of G (each direction
            is used), so it crosses the bridge; move that cube vertex to 0.
     path without d1:d2: the first flip is not d, where some automorphism of G maps d to a smaller number.
     path with d1:d2: the first flip is d1, the last is d2.  That all needed pairs are present is checked by check_all.py."""
import itertools, lzma, sys

def setup(k):
    global n, N, FULL, CUBE
    n, N = k, 1 << k; FULL = (1 << N) - 1; CUBE = [sum(1 << x for x in range(N) if not x >> d & 1) for d in range(n)]

def check(lines, mode, es, cube=None):
    E = {frozenset(map(int, e.split("-"))) for e in es.split(",")}; setup(1 + max(map(max, E))); path = mode == "path"; var = {}; k = 0
    for x in range(N):
        for d in range(n):
            if not x >> d & 1: k += 1; var[k] = ("e", x, d)
    if path:
        for x in range(N):
            if bin(x).count("1") & 1: k += 1; var[k] = ("z", x)
    at = [[] for _ in range(N)]                                        # variables at each vertex
    for v, t in var.items():
        at[t[1]].append(v)
        if t[0] == "e": at[t[1] | 1 << t[2]].append(v)
    num = {t: v for v, t in var.items()}; ed = lambda x, d: num["e", x & ~(1 << d), d]; states = []
    for x in range(N):
        s = [{ed(x, d)} for d in range(n)] if path and x == 0 else [{ed(x, a), ed(x, b)} for a, b in map(tuple, E)]
        if path and bin(x).count("1") & 1: s += [{ed(x, d), num["z", x]} for d in range(n)]
        states.append(s)
    aut = [p for p in itertools.permutations(range(n)) if all(frozenset(p[i] for i in e) in E for e in E)] if path and not cube else []
    ends = {v for v, t in var.items() if t[0] == "z"}; cnt = dict.fromkeys(("local", "cut", "loop", "end", "choice"), 0); units = []
    def connected(removed):
        ok = CUBE[:]
        for v in removed: ok[var[v][2]] &= ~(1 << var[v][1])
        S = 1
        while True:
            T = S
            for d in range(n): T |= (T & ok[d]) << (1 << d) | (T >> (1 << d)) & ok[d]
            if T == S: return S == FULL
            S = T
    def why(c):
        s = set(c)
        if len(c) == 1 and var[abs(c[0])][0] == "e" and var[abs(c[0])][1] == 0:
            d = var[abs(c[0])][2]
            if (cube and c[0] > 0 and d == cube[0]) or (not path and c[0] > 0) or (path and not cube and c[0] < 0 and any(p[d] < d for p in aut)):
                units.append(c[0]); return "choice"
        V = lambda t: {t[1], t[1] | 1 << t[2]} if t[0] == "e" else {t[1]}
        for x in set.intersection(*(V(var[abs(l)]) for l in c)):
            if all(any((l > 0) == (abs(l) in st) for l in c) for st in states[x]): return "local"
        if path and s == ends or path and len(c) == 2 and c[0] != c[1] and max(c) < 0 and {-l for l in c} <= ends: return "end"
        if cube and len(c) == 2 and min(c) < 0 < max(c) and -min(c) in ends and max(c) == ed(var[-min(c)][1], cube[1]): return "choice"
        if min(c) > 0 and not s & ends and not connected(c): return "cut"
        if max(c) < 0 and not {-l for l in c} & ends and len(s) < N:
            up = list(range(N))
            def root(a):
                while up[a] != a: a = up[a]
                return a
            for l in s:
                _, x, d = var[-l]; a, b = root(x), root(x | 1 << d)
                if a == b: return "loop"
                up[a] = b
        return None
    head = lines[0].split()
    if head[:2] != ["p", "cnf"] or int(head[2]) != len(var) or int(head[3]) != len(lines) - 1: return "bad header"
    for i, l in enumerate(lines[1:]):
        c = [int(t) for t in l.split()]
        if len(c) < 2 or c[-1] != 0 or 0 in c[:-1]: return f"bad line {i + 2}"
        w = why(c[:-1])
        if w is None: return f"clause {i + 1} not justified: {c[:12]}"
        cnt[w] += 1
    if not path:                                                       # both units together must be one bridge
        d = [var[u][2] for u in units]; b = frozenset(d)
        if units and (len(units) != 2 or b not in E): return "units are not an edge of G"
        if units:
            r = {d[0]}
            while (m := r | {q for e in E - {b} if e & r for q in e}) != r: r = m
            if d[1] in r: return f"{sorted(b)} is not a bridge"
    return cnt, [("+" if u > 0 else "-") + str(var[abs(u)][2]) for u in units]

def load(p): return (lzma.open(p, "rt") if p.endswith(".xz") else open(p)).read().splitlines()

if __name__ == "__main__":
    a = sys.argv[1:]; cube = tuple(map(int, a[3].split(":"))) if len(a) > 3 else None
    r = check(load(a[0]), a[1], a[2], cube)
    if isinstance(r, str): print("FORMULA REJECTED", a[0].split("/")[-1], r); sys.exit(1)
    print("FORMULA OK", a[0].split("/")[-1], r[0], "choices at 0:", *r[1])
