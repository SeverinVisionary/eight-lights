#!/usr/bin/env python3
"""check_all.py formulas | proofs     exit 0 and a last line `... OK` only if everything holds.
formulas: 1. every formula in proofs/ is justified clause by clause (check_formula.py) and has the sha256 of formulas.sha256;
             planted defects are rejected;
          2. the split cases cover every pair (first flip, last flip) up to symmetries of G and reversal;
          3. the graphs without a code in graphs.txt.gz are exactly those contained in a graph of cases.txt (a code of a subgraph
             is a code of the graph).
proofs:   every packed proof is unpacked, turned into LRAT by drat-trim and accepted by cake_lpr (about 10 minutes, 5 GB of memory).
          Needs drat-trim and cake_lpr on the path and the program corepack in the folder named by $BIN."""
import gzip, hashlib, itertools, lzma, os, subprocess, sys, tempfile
from multiprocessing import Lock, Pool
import check_formula as F
def name(t): return t[0] + ("_" + t[4].replace(":", "") if len(t) > 4 else "") + "_" + t[2]
CASES = [l.split() for l in open("cases.txt")]; SHA = dict(l.split()[::-1] for l in open("formulas.sha256"))
def edges(s): return frozenset(frozenset(map(int, e.split("-"))) for e in s.split(","))
def start(k): global LOCK; LOCK = k

def formula(t):
    p = f"proofs/{name(t)}.cnf.xz"; L = F.load(p); cube = tuple(map(int, t[4].split(":"))) if len(t) > 4 else None; r = F.check(L, t[2], t[3], cube); bad = []
    if isinstance(r, str): bad.append(r)
    if hashlib.sha256(("\n".join(L) + "\n").encode()).hexdigest() != SHA[name(t) + ".cnf"]: bad.append("sha256 differs from formulas.sha256")
    # planted defects, each wrong for some legal code state: a cut without one of its edges; "not both of a, b" turned into "b only with a"
    # (b can be used without a: a and b are not joined in G, or are two ends); a forced edge at another vertex than 0
    h = L[0].split(); two = [l.split() for l in L[1:] if len(l.split()) == 3 and l.count("-") == 2]; w = two[len(two) // 2]
    for c, what in ((" ".join(L[-1].split()[1:]), "cut without an edge"), (f"{-int(w[0])} {w[1]} 0", "changed sign"), ("20 0", "forced edge")):
        if not isinstance(F.check([f"p cnf {h[2]} 1", c], t[2], t[3], cube), str): bad.append("planted defect accepted: " + what)
    return name(t), bad, r

def proof(t):
    n = name(t)
    with tempfile.TemporaryDirectory() as d:
        open(d + "/f.cnf", "wb").write(lzma.open(f"proofs/{n}.cnf.xz").read()); packed = lzma.open(f"proofs/{n}.core.xz").read()
        open(d + "/f.core", "wb").write(subprocess.run([os.environ["BIN"] + "/corepack", "d"], input=packed, capture_output=True, check=True).stdout); del packed
        subprocess.run(["drat-trim", d + "/f.cnf", d + "/f.core", "-L", d + "/f.lrat", "-t", "20000"], capture_output=True)
        with LOCK: o = subprocess.run(["cake_lpr", d + "/f.cnf", d + "/f.lrat"], capture_output=True, text=True).stdout
        size = os.path.getsize(d + "/f.lrat")
    return n, "s VERIFIED UNSAT" in o.splitlines(), size

def cover(ts):
    E = edges(ts[0][3]); aut = [p for p in itertools.permutations(range(8)) if all(frozenset(p[i] for i in e) in E for e in E)]; col = {0: 0}
    while len(col) < 8:
        for a, b in map(tuple, E):
            if a in col: col[b] = 1 - col[a]
            elif b in col: col[a] = 1 - col[b]
    assert_ = all(col[a] != col[b] for a, b in map(tuple, E))                     # bipartite: 255 flips alternate, so the first and last have one colour
    need = {(a, b) for a in range(8) for b in range(8) if not assert_ or col[a] == col[b]}; have = set()
    for t in ts:
        a, b = map(int, t[4].split(":"))
        for p in aut: have |= {(p[a], p[b]), (p[b], p[a])}
    return need <= have, len(need)

if __name__ == "__main__":
    bad = 0; what = sys.argv[1]
    if what == "formulas":
        with Pool() as pool:
            for n, b, r in pool.imap(formula, CASES): bad += bool(b); print(n, "formula", "BAD " + "; ".join(b) if b else f"OK {r[0]} choices {' '.join(r[1])}", flush=True)
        done = {(t[3], t[2]) for t in CASES if len(t) == 4 and t[1] == "8"}
        for g in sorted({t[3] for t in CASES if len(t) > 4}): ok, k = cover([t for t in CASES if len(t) > 4 and t[3] == g]); bad += not ok; print("split of", g, "covers all", k, "pairs:", ok); done |= {(g, "path")} if ok else set()
        T = [l.split() for l in gzip.open("graphs.txt.gz", "rt")]; P = list(itertools.permutations(range(8)))
        for m, col in (("path", 2), ("cycle", 3)):
            no = {t[0] for t in T if t[col].endswith("=no")}; top = [edges(e) for e, k in done if k == m or k == "path" and m == "cycle"]     # no path code -> no closed code
            inside = lambda s: any(len(s) <= len(G) and any(all(frozenset(p[i] for i in e) in G for e in s) for p in P) for G in top)
            small = [t for t in T if len(edges(t[1])) <= max(map(len, top))]; got = {t[0] for t in small if inside(edges(t[1]))}
            ok = got == no; bad += not ok; print(f"{m}: {len(T)} graphs, {len(no)} without a code, {'exactly the ones inside a graph of the case list' if ok else 'DIFFERENT ' + str(got ^ no)}")
    elif what == "proofs":
        with Pool(3, start, (Lock(),)) as pool:
            for n, ok, size in pool.imap(proof, CASES): bad += not ok; print(n, "proof of", size, "bytes", "accepted by cake_lpr" if ok else "REJECTED", flush=True)
    else: sys.exit(__doc__)
    print(what.upper(), "OK" if not bad else f"FAILED: {bad}"); sys.exit(bool(bad))
