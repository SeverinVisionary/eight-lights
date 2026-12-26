#!/usr/bin/env python3
"""check_figure.py: the graphs that graphs.txt.gz lists without a cyclic code are the nine graphs A, ..., I drawn in the paper, up to the names of the
vertices, and those without any code are A, B, C, D.  The nine are written down here from the drawing, not taken from another file.
As a test, each of the nine with one end of one edge moved must not be accepted as the same graph.  Exit 0 and `FIGURE OK` if all holds."""
import gzip, itertools, sys
def path(*v): return list(zip(v, v[1:]))
def star(c, *v): return [(c, x) for x in v]
FIG = {
    "A": path(0, 1, 2, 3, 4, 5, 6, 7),                                      # the row
    "B": [(0, 1)] + star(0, 2, 3, 4) + star(1, 5, 6, 7),                    # two joined vertices with 3 + 3 further ones
    "C": [(0, 1)] + star(0, 2, 3) + star(1, 4, 5, 6, 7),                    # the same with 2 + 4
    "D": path(0, 1, 2, 3) + star(0, 4, 5) + star(3, 6, 7),                  # a path of four vertices, two more at each end
    "E": [(0, 1)] + star(0, 2) + star(1, 3, 4, 5, 6, 7),                    # two joined vertices with 1 + 5
    "F": path(0, 1, 2, 3, 4, 5) + star(5, 6, 7),                            # a path of six vertices, two more at one end
    "G": path(0, 1, 2, 3, 4) + star(4, 5, 6, 7),                            # a path of five vertices, three more at one end
    "H": path(0, 1, 2, 3, 4, 5, 6) + star(2, 7),                            # three legs with 4, 2 and 1 edges
    "I": path(0, 1, 2, 3, 4, 5) + [(5, 6), (6, 7), (7, 5)]}                 # a triangle with a tail of five edges
S = lambda E: frozenset(frozenset(e) for e in E)
def degrees(E): return tuple(sorted(sum(v in e for e in E) for v in range(8)))
def same(E, F): return len(E) == len(F) and degrees(E) == degrees(F) and any(all(frozenset(p[v] for v in e) in F for e in E) for p in itertools.permutations(range(8)))
FIG = {k: S(E) for k, E in FIG.items()}; no = {"path": [], "cycle": []}
for l in gzip.open("graphs.txt.gz", "rt"):
    t = l.split()
    for m, s in (("path", t[2]), ("cycle", t[3])):
        if s == m + "=no": no[m].append((t[0], S(tuple(map(int, e.split("-"))) for e in t[1].split(","))))
ok = True
for m, letters in (("path", "ABCD"), ("cycle", "ABCDEFGHI")):
    found = {g: [k for k in FIG if same(FIG[k], E)] for g, E in no[m]}
    good = sorted(k for f in found.values() for k in f) == list(letters) and all(len(f) == 1 for f in found.values()); ok &= good
    print(f"without a {'cyclic ' * (m == 'cycle')}code:", ", ".join(f"{g} = {'/'.join(f) or 'NOT IN THE FIGURE'}" for g, f in sorted(found.items(), key=lambda x: x[1])), "-", "as drawn" if good else "WRONG")
moved = refused = 0
for k, E in FIG.items():                                                    # an end vertex is hung on another place, such that another graph arises
    leaf = next(e for e in E if any(sum(v in f for f in E) == 1 for v in e)); a = next(v for v in leaf if sum(v in f for f in E) == 1); b, = leaf - {a}
    D = next(F for c in range(8) if c not in (a, b) for F in [E - {leaf} | {frozenset((a, c))}] if degrees(F) != degrees(E))
    moved += 1; refused += not same(D, E)
print(f"{refused} of {moved} changed drawings refused"); ok &= refused == moved == 9
print("FIGURE OK" if ok else "FIGURE WRONG"); sys.exit(not ok)
