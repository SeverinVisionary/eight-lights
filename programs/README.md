# Which graphs on eight vertices have a Gray code? Codes, formulas and proofs

In this folder "the paper" means the complete proof, `../proof/gray-proof.pdf`. Numbers of lemmas and propositions are those of that text.

This folder belongs to the paper "Which Graphs on Eight Vertices Have a Gray Code?" by Hanyu Yang. The definitions, the lemmas and the proofs are in the paper.

The programs, the proofs and this text were produced by large language models (Claude, by Anthropic), directed by the author. At the time of writing no person has checked them.

## What a code is
Let G be a graph whose vertices are n switches. A code for G is a list of all 2^n settings, each once, neighbours in the list differing in one switch, such that two switches flipped one directly after the other are joined in G. It is cyclic if one more flip leads back to the first setting, and this flip is joined to the one before it and to the first one. In the files the switches are numbered from 0, and a code is written as the word of its flips.

## Repeat every check
```
./verify.sh WORKDIR quick      # all but the proofs; a few minutes
./verify.sh WORKDIR            # everything; about a quarter of an hour, 5 GB of memory
```
Needed are `g++`, Python 3 (standard library only) and `xz`; for the proofs also `drat-trim` (github.com/marijnheule/drat-trim, commit 2e3b2dc) and `cake_lpr` (github.com/tanyongkiam/cake_lpr, commit 2f20b14) on the path. The last line must be `ALL OK`. The output of a full run is in `results/verify.txt`.

| file | what it is |
|---|---|
| `graphs.txt.gz` | the 11,117 connected graphs on eight vertices, and for each whether it has a code (`path=`) and a cyclic code (`cycle=`) |
| `codes.txt` | 42 graphs with a word: 20 codes (`path`) and 22 cyclic codes (`cycle`) |
| `cases.txt` | the graphs without a code: 24 cases for eight vertices and one for the row of nine. `0:3` at the end means: first flip 0, last flip 3 |
| `proofs/*.cnf.xz` | the 25 formulas; `formulas.sha256` has their checksums |
| `proofs/*.core.xz` | their proofs, trimmed and packed with `corepack.cpp` |

| program | what it checks |
|---|---|
| `check_codes.py` | each word is a code; each graph marked "yes" contains a graph with a word; damaged words are refused |
| `check_figure.py` | the nine graphs without a cyclic code are the graphs A to I of the paper, and the four without a code are A to D |
| `check_formula.py` | every clause of a formula is of one of the five kinds in the paper |
| `check_all.py formulas` | runs `check_formula.py` on all formulas and on damaged clauses; no pair of first and last flip is missing; the graphs marked "no" are those inside a graph of `cases.txt` |
| `check_all.py proofs` | unpacks each proof; `drat-trim` brings it to the form LRAT, `cake_lpr` checks it |
| `second/lists_b.cpp` | second program for the codes, the table and the pairs of flips; also that the list of graphs is complete |
| `second/formula_b.cpp` | second program for the formulas; for the 24 formulas on eight vertices it also tries the clauses about the whole cube on 2000 real codes |
| `second/damaged.py` | plants four errors in each formula; `formula_b` must refuse all |
| `ring/ring_codes.py` | five cyclic codes for the ring of eight, that they are different up to symmetry, the trips through the cube-connected cycle, and three tours that fail only at the pair of last and first flip |
| `ring/small_rings.py` | complete search on the rings of four, five and six; "weak" means that the pair of last and first flip is free |

The proof trusts the arguments in the paper, one of the two programs for each check, and `cake_lpr`. The list of graphs, the comparison with the figure and the files in `ring/` are checked by one program only. The proof does not trust `drat-trim`, `corepack.cpp` or anything in `making/`: a wrong step there leads to a refusal, not to a wrong "yes".

## The ring of eight
That the ring of eight has a cyclic code is not new. Mark Cooke found one in 2002; it is printed on the web page of the paper of Bultena and Ruskey, https://webhome.cs.uvic.ca/~ruskey/Publications/TransGray/TransGray.html. The second word of `ring/five_codes.txt` is the same code up to symmetry; it was found here again by a search. The programs do not repeat the comparison with the web page.

Some programs and their output say "closed code" for "cyclic code". For the five kinds of clauses they say place, way, ring, end and start; the paper calls them local, cut, subtour, end and start.

## Names of the graphs
`g43270156` is the graph A of the paper (the row), `g150732800` B, `g260145152` (also `S42`) C, `g41304064` (also `DF`) D, `g264273920` E, `g147349512` F, `g164642880` G, `g210241040` H, `g235929905` I, `g6466304` the ring, `P9` the row of nine. The number codes the edges.

## Numbers in the formulas
The edges {x, x + 2^d} of the cube, bit d of x being 0, are numbered 1, 2, ... in the order of x, then d. In the files for codes that need not close, the settings x with an odd number of ones follow in the order of x; such a variable says that x is the last setting.

## How they were found
`making/graphs.cpp` lists the graphs, `making/splits.py` the pairs of first and last flips, `making/gsolve2.cpp` searches with the solver CaDiCaL (it needs its library, version 2 or later). Its opening comment describes the options.

Licence: MIT.
