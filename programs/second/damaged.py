#!/usr/bin/env python3
"""damaged.py WORKDIR    run in the folder of verify.sh.  Every formula gets four planted errors; formula_b must refuse each of them.
 a cut clause loses an edge / a clause changes one sign / a clause that forces an edge far from the word 0 is added / a clause forbids a pair
 of flips that G allows."""
import lzma, random, subprocess, sys
W = sys.argv[1]; random.seed(5); caught = total = 0
def refused(lines, args):
    open(W + "/d.cnf", "w").write("\n".join(lines) + "\n"); return "FORMULA WRONG" in subprocess.run([W + "/formula_b", W + "/d.cnf", *args], capture_output=True, text=True).stdout
for l in open("cases.txt"):
    t = l.split(); name = t[0] + ("_" + t[4].replace(":", "") if len(t) > 4 else "") + "_" + t[2]; args = t[1:]; n = int(t[1])
    L = lzma.open(f"proofs/{name}.cnf.xz", "rt").read().splitlines(); h = L[0].split(); C = [[int(z) for z in c.split()[:-1]] for c in L[1:]]
    show = lambda K: [f"p cnf {h[2]} {len(K)}"] + [" ".join(map(str, c)) + " 0" for c in K]
    assert not refused(L, args); at = lambda d: d + 1                                      # number of the edge {0, 2^d}
    cut = [i for i, c in enumerate(C) if len(c) > 2 * n and min(c) > 0]; i = random.choice(cut); k = random.randrange(len(C[i]))
    E = {frozenset(map(int, e.split("-"))) for e in t[3].split(",")}
    plants = [C[:i] + [C[i][:k] + C[i][k + 1:]] + C[i + 1:], C + [[n + 5]], C[:i] + [[-C[i][0]] + C[i][1:]] + C[i + 1:]]
    a, b = sorted(random.choice(sorted(map(tuple, map(sorted, E)))))                       # a legal pair of flips at the word 2^n - 1
    num = {}; q = 0
    for x in range(1 << n):
        for d in range(n):
            if not x >> d & 1: q += 1; num[x, d] = q
    top = (1 << n) - 1; plants.append(C + [[-num[top ^ 1 << a, a], -num[top ^ 1 << b, b]]])
    for K in plants: total += 1; caught += refused(show(K), args)
print(f"planted errors refused: {caught} of {total}"); sys.exit(caught != total or not total)
