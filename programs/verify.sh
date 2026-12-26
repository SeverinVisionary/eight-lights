#!/bin/bash
# verify.sh [WORKDIR] [quick]   Repeats every check of the paper.  Needs g++, Python 3 (standard library), xz, drat-trim and cake_lpr on the path.
# With "quick" the proofs of the 25 formulas are not checked again: about 5 minutes, and drat-trim and cake_lpr are not needed.
# The proofs take about 10 minutes more and 5 GB of memory.
cd "$(dirname "$0")" || exit 1; W=${1:-$(mktemp -d)}; mkdir -p "$W"; W=$(cd "$W" && pwd); export BIN=$W LC_ALL=C PYTHONDONTWRITEBYTECODE=1; stop() { echo "STOP: $1"; exit 1; }
g++ -O2 -o "$W/lists_b" second/lists_b.cpp && g++ -O2 -o "$W/formula_b" second/formula_b.cpp && g++ -O2 -o "$W/corepack" corepack.cpp || stop compile
echo "-- the codes, and which graphs contain one"; python3 check_codes.py || stop codes
echo "-- the nine graphs of the figure"; python3 check_figure.py || stop figure
echo "-- the formulas and the table"; python3 check_all.py formulas || stop formulas
echo "-- second programs: list of graphs, codes, table"; gzip -dc graphs.txt.gz > "$W/graphs.txt"; "$W/lists_b" "$W/graphs.txt" codes.txt cases.txt || stop "second lists"
echo "-- second programs: formulas"
while read -r name n mode edges split; do f=${name}${split:+_${split/:/}}_$mode; xz -dc "proofs/$f.cnf.xz" > "$W/f.cnf"
  echo "$f: $("$W/formula_b" "$W/f.cnf" "$n" "$mode" "$edges" $split codes.txt)" | tee "$W/last"; grep -q "FORMULA OK" "$W/last" || stop "second formula check"; done < cases.txt
python3 second/damaged.py "$W" || stop "a damaged formula was accepted"
echo "-- the ring"; (cd ring && python3 ring_codes.py && python3 small_rings.py) || stop ring
[ "$2" = quick ] || { echo "-- the proofs"; python3 check_all.py proofs || stop proofs; }
echo "ALL OK${2:+ (proofs not checked again)}"
