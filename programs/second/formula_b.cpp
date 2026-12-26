// formula_b FILE.cnf n cycle|path a-b,c-d,... [first:last] [CODES]
// Second check that a formula says the right thing, written separately from check_formula.py.  Exit 0 and "FORMULA OK" only if every
// clause is true for every code of the graph G in the position described below.
//
// Numbers in the file.  The edges {x, x + 2^d} of the cube (bit d of x is 0) are numbered 1, 2, ... in the order of x, then d.  For
// codes that need not close, the words x with an odd number of ones follow in the order of x: "x is the last word".
// Position.  cycle: at the word 0 the flips a and b meet, where a-b is an edge of G whose removal cuts G in two.
//            path:  the first word is 0.  Without first:last the first flip may be assumed to be the smallest in its class under the
//                   symmetries of G.  With first:last the first and the last flip are given.
// Every clause must be of one of these kinds.
//   place  all its variables belong to one word x, and it is true in each of the finitely many ways a code can pass through x;
//   way    edges only, all positive: without these edges the cube falls apart, so a code uses one of them;
//   ring   edges only, all negative, fewer than 2^n: they contain a closed ring, so a code misses one of them;
//   end    there is a last word, or there are not two;
//   start  one of the assumptions about the position.
// With CODES (n = 8) the clauses "way" and "ring" are also tried on 2000 real codes, moved by random symmetries of the cube.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>
using namespace std;
typedef vector<int> V;
static int n, N, nEdge, nVar;
static bool closedCode;
static V from, dir, lastWord;         // of an edge: lower word and bit; lastWord[v - nEdge - 1] = x
static vector<V> edgeAt;              // edgeAt[x][d]
static V endAt;                       // variable "x is the last word", or 0
static vector<vector<char>> joined;

static bool cubeHolds(const V& gone) {  // is the cube without these edges in one piece?
  static vector<char> dead;
  dead.assign(nEdge + 1, 0);
  for (int v : gone) dead[v] = 1;
  vector<char> met(N, 0);
  V todo{0};
  met[0] = 1;
  int count = 1;
  while (!todo.empty()) {
    int x = todo.back();
    todo.pop_back();
    for (int d = 0; d < n; d++) {
      int y = x ^ 1 << d;
      if (!met[y] && !dead[edgeAt[x][d]]) met[y] = 1, count++, todo.push_back(y);
    }
  }
  return count == N;
}
static bool hasRing(const V& e) {  // take away words with fewer than two of the edges until none is left
  vector<V> at(N);
  for (int v : e) at[from[v]].push_back(v), at[from[v] ^ 1 << dir[v]].push_back(v);
  V deg(N), todo;
  vector<char> gone(nEdge + 1, 0);
  int left = e.size();
  for (int x = 0; x < N; x++) {
    deg[x] = at[x].size();
    if (deg[x] == 1) todo.push_back(x);
  }
  while (!todo.empty()) {
    int x = todo.back();
    todo.pop_back();
    if (deg[x] != 1) continue;
    for (int v : at[x])
      if (!gone[v]) {
        gone[v] = 1, left--;
        int y = from[v] == x ? from[v] ^ 1 << dir[v] : from[v];
        deg[x]--;
        if (--deg[y] == 1) todo.push_back(y);
      }
  }
  return left > 0;
}
static bool holdsAt(int x, const V& c) {  // true in every way a code can pass through x?
  auto value = [&](int v, int a, int b, bool end) {
    return v > nEdge ? end : v == edgeAt[x][a] || (b >= 0 && v == edgeAt[x][b]);
  };
  auto holds = [&](int a, int b, bool end) {
    for (int l : c)
      if (value(abs(l), a, b, end) == (l > 0)) return true;
    return false;
  };
  if (!closedCode && x == 0) {  // the first word: one flip
    for (int a = 0; a < n; a++)
      if (!holds(a, -1, false)) return false;
    return true;
  }
  for (int a = 0; a < n; a++) {
    for (int b = 0; b < a; b++)
      if (joined[a][b] && !holds(a, b, false)) return false;
    if (endAt[x] && !holds(a, -1, true)) return false;  // the last word: one flip
  }
  return true;
}
int main(int argc, char** argv) {
  if (argc < 5) return 2;
  n = atoi(argv[2]), N = 1 << n, closedCode = !strcmp(argv[3], "cycle");
  string es = argv[4];
  int first = -1, last = -1;
  const char* codes = nullptr;
  for (int i = 5; i < argc; i++) {
    if (strlen(argv[i]) == 3 && argv[i][1] == ':') first = argv[i][0] - '0', last = argv[i][2] - '0';
    else codes = argv[i];
  }
  joined.assign(n, vector<char>(n, 0));
  for (size_t i = 0; i + 2 < es.size(); i += 4) joined[es[i] - '0'][es[i + 2] - '0'] = joined[es[i + 2] - '0'][es[i] - '0'] = 1;
  from.push_back(0), dir.push_back(0);
  edgeAt.assign(N, V(n, 0));
  endAt.assign(N, 0);
  for (int x = 0; x < N; x++)
    for (int d = 0; d < n; d++)
      if (!(x >> d & 1)) from.push_back(x), dir.push_back(d), edgeAt[x][d] = edgeAt[x | 1 << d][d] = from.size() - 1;
  nVar = nEdge = from.size() - 1;
  if (!closedCode)
    for (int x = 0; x < N; x++)
      if (__builtin_popcount(x) & 1) endAt[x] = ++nVar, lastWord.push_back(x);
  V lowest(n);  // smallest number that a symmetry of G can move here
  iota(lowest.begin(), lowest.end(), 0);
  V p = lowest;
  if (!closedCode && first < 0) do {
      bool sym = true;
      for (int a = 0; a < n && sym; a++)
        for (int b = 0; b < a && sym; b++) sym = joined[a][b] == joined[p[a]][p[b]];
      if (sym) for (int a = 0; a < n; a++) lowest[a] = min(lowest[a], p[a]);
    } while (next_permutation(p.begin(), p.end()));
  vector<vector<char>> real;  // real codes as sets of edges, for the test at the end
  if (codes && n == 8) {
    vector<string> w;
    ifstream f(codes);
    for (string a, b, c, d; f >> a >> b >> c >> d;)
      if (!closedCode || b == "cycle") w.push_back(d.substr(5));
    mt19937 rnd(7);
    for (int i = 0; i < 2000; i++) {
      const string& s = w[rnd() % w.size()];
      V q(n);
      iota(q.begin(), q.end(), 0);
      shuffle(q.begin(), q.end(), rnd);
      int x = rnd() % N;
      vector<char> used(nEdge + 1, 0);
      for (char ch : s) used[edgeAt[x][q[ch - '0']]] = 1, x ^= 1 << q[ch - '0'];
      real.push_back(used);
    }
  }
  ifstream f(argv[1]);
  string line, h1, h2;
  getline(f, line);
  istringstream head(line);
  int hv, hc, count[5] = {0}, number = 0;
  head >> h1 >> h2 >> hv >> hc;
  if (h1 != "p" || h2 != "cnf" || hv != nVar) { puts("FORMULA WRONG header"); return 1; }
  V forced;
  while (getline(f, line)) {
    istringstream s(line);
    V c;
    int l;
    bool closedLine = false;
    while (s >> l) {
      if (l == 0) { closedLine = true; break; }
      c.push_back(l);
    }
    string rest;
    number++;
    int kind = -1;
    if (!closedLine || (s >> rest) || c.empty()) { printf("FORMULA WRONG line %d\n", number + 1); return 1; }
    bool allEdges = true, plus = true, minus = true;
    for (int v : c) {
      if (abs(v) > nVar) { puts("FORMULA WRONG number"); return 1; }
      allEdges &= abs(v) <= nEdge, plus &= v > 0, minus &= v < 0;
    }
    V a;
    for (int v : c) a.push_back(abs(v));
    // place
    V words;
    if (a[0] > nEdge) words = {lastWord[a[0] - nEdge - 1]};
    else words = {from[a[0]], from[a[0]] ^ 1 << dir[a[0]]};
    for (int x : words) {
      bool here = true;
      for (int v : a) here &= v > nEdge ? lastWord[v - nEdge - 1] == x : from[v] == x || (from[v] ^ 1 << dir[v]) == x;
      if (here && kind < 0 && holdsAt(x, c)) kind = 0;
    }
    if (kind < 0 && allEdges && plus && a.size() > 1 && !cubeHolds(a)) kind = 1;
    if (kind < 0 && allEdges && minus) {
      V u = a;
      sort(u.begin(), u.end());
      u.erase(unique(u.begin(), u.end()), u.end());
      if ((int)u.size() < N && hasRing(u)) kind = 2;
    }
    if (kind < 0 && !closedCode) {
      set<int> u(a.begin(), a.end());
      if (plus && *u.begin() == nEdge + 1 && (int)u.size() == nVar - nEdge) kind = 3;
      if (minus && u.size() == 2 && *u.begin() > nEdge) kind = 3;
    }
    if (kind < 0 && a.size() == 1 && allEdges && from[a[0]] == 0) {
      int d = dir[a[0]];
      if (closedCode && plus) kind = 4, forced.push_back(d);
      if (!closedCode && first >= 0 && plus && d == first) kind = 4;
      if (!closedCode && first < 0 && minus && lowest[d] < d) kind = 4;
    }
    if (kind < 0 && first >= 0 && c.size() == 2) {  // if x is the last word, the last flip is used there
      int z = min(c[0], c[1]), e = max(c[0], c[1]);
      if (z < -nEdge && e > 0 && e <= nEdge && e == edgeAt[lastWord[-z - nEdge - 1]][last]) kind = 4;
    }
    if (kind < 0) { printf("FORMULA WRONG clause %d cannot be justified: %s\n", number, line.substr(0, 60).c_str()); return 1; }
    if (kind == 1 || kind == 2)
      for (auto& r : real) {
        bool good = false;
        for (int v : c) good |= (r[abs(v)] != 0) == (v > 0);
        if (!good) { printf("FORMULA WRONG clause %d is false for a real code\n", number); return 1; }
      }
    count[kind]++;
  }
  if (number != hc) { puts("FORMULA WRONG number of clauses"); return 1; }
  if (!forced.empty()) {  // a and b: an edge of G, and G falls apart without it
    if (forced.size() != 2 || !joined[forced[0]][forced[1]]) { puts("FORMULA WRONG start"); return 1; }
    int a = forced[0], b = forced[1], met = 1 << a;
    for (int r = 0; r < n; r++)
      for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
          if (joined[i][j] && met >> i & 1 && !(i == a && j == b) && !(i == b && j == a)) met |= 1 << j;
    if (met >> b & 1) { puts("FORMULA WRONG start: G holds together without this edge"); return 1; }
  }
  printf("FORMULA OK place %d way %d ring %d end %d start %d, tried on %zu real codes\n", count[0], count[1], count[2], count[3], count[4], real.size());
}
