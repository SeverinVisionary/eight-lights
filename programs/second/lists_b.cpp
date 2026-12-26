// lists_b GRAPHS CODES CASES
// Second check of the list of graphs, of the codes and of the table, written separately from check_codes.py and check_all.py.
//  1. The list holds every connected graph on 8 vertices once: the smallest picture of each graph under all 40320 renumberings is
//     computed, no two are equal, and the sizes of the classes add up to the number of connected graphs with vertices 0..7,
//     which is counted here by the usual recursion.
//  2. Every word of CODES is a code for its graph.
//  3. A graph is marked "yes" exactly if it contains a graph with a checked word, and "no" exactly if it is contained in a graph
//     of CASES (all renumberings are tried).  No graph is both.
//  4. Where CASES treats a graph in parts, by first and last flip, no part is missing: every pair (a, b) with a walk of 254 steps
//     from a to b in the graph is taken to a pair of CASES by a symmetry of the graph, or its reverse is.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
using namespace std;
typedef uint32_t U;
static int bitOf[8][8];
static vector<array<array<U, 128>, 4>> table_;  // for every renumbering: image of 7 edges at a time

static U parse(const string& s) {  // "a-b,c-d,..."
  U g = 0;
  for (size_t i = 0; i + 2 < s.size(); i += 4) g |= 1u << bitOf[s[i] - '0'][s[i + 2] - '0'];
  return g;
}
static U image(const array<array<U, 128>, 4>& t, U g) {
  return t[0][g & 127] | t[1][g >> 7 & 127] | t[2][g >> 14 & 127] | t[3][g >> 21 & 127];
}
static bool isCode(const string& w, U g, bool closed) {
  if (w.size() != (closed ? 256u : 255u)) return false;
  set<int> met;
  int at = 0;
  met.insert(0);
  for (size_t i = 0; i < w.size(); i++) {
    if (w[i] < '0' || w[i] > '7') return false;
    if (i > 0 && (w[i] == w[i - 1] || !(g >> bitOf[w[i] - '0'][w[i - 1] - '0'] & 1))) return false;
    at ^= 1 << (w[i] - '0');
    met.insert(at);
  }
  if (met.size() != 256) return false;
  if (!closed) return true;
  char a = w.front(), b = w.back();
  return at == 0 && a != b && (g >> bitOf[a - '0'][b - '0'] & 1);
}

int main(int argc, char** argv) {
  if (argc != 4) return 2;
  int k = 0;
  vector<pair<int, int>> ends;
  for (int a = 0; a < 8; a++)
    for (int b = a + 1; b < 8; b++) bitOf[a][b] = bitOf[b][a] = k++, ends.push_back({a, b});
  array<int, 8> p{0, 1, 2, 3, 4, 5, 6, 7};
  do {
    array<array<U, 128>, 4> t;
    for (int c = 0; c < 4; c++)
      for (int m = 0; m < 128; m++) {
        U v = 0;
        for (int i = 0; i < 7; i++)
          if (m >> i & 1) v |= 1u << bitOf[p[ends[7 * c + i].first]][p[ends[7 * c + i].second]];
        t[c][m] = v;
      }
    table_.push_back(t);
  } while (next_permutation(p.begin(), p.end()));
  // number of connected graphs with vertices 0..n-1
  uint64_t con[9] = {0}, binom[9][9] = {{0}};
  for (int n = 0; n <= 8; n++)
    for (int j = 0; j <= n; j++) binom[n][j] = j == 0 || j == n ? 1 : binom[n - 1][j - 1] + binom[n - 1][j];
  for (int n = 1; n <= 8; n++) {
    con[n] = 1ull << (n * (n - 1) / 2);
    for (int j = 1; j < n; j++) con[n] -= binom[n - 1][j - 1] * con[j] * (1ull << ((n - j) * (n - j - 1) / 2));
  }
  struct G { string name; U g; bool yes[2]; };
  vector<G> all;
  ifstream f(argv[1]);
  for (string name, e, a, b; f >> name >> e >> a >> b;)
    all.push_back({name, parse(e), {a == "path=yes", b == "cycle=yes"}});
  set<U> least;
  uint64_t sum = 0;
  int bad = 0;
  for (auto& x : all) {
    U best = ~0u;
    int fixed = 0;
    for (auto& t : table_) {
      U h = image(t, x.g);
      best = min(best, h);
      fixed += h == x.g;
    }
    least.insert(best);
    sum += 40320 / fixed;
    int seen = 1;
    for (int r = 0; r < 8; r++)
      for (int i = 0; i < 28; i++)
        if (x.g >> i & 1 && ((seen >> ends[i].first ^ seen >> ends[i].second) & 1)) seen |= 1 << ends[i].first | 1 << ends[i].second;
    bad += seen != 255;
  }
  bool complete = least.size() == all.size() && sum == con[8] && bad == 0;
  printf("%zu graphs, %zu different, all connected: %s; sizes of the classes add up to %llu, connected graphs with 8 named vertices: %llu\n",
         all.size(), least.size(), bad ? "NO" : "yes", (unsigned long long)sum, (unsigned long long)con[8]);
  vector<U> have[2], lack[2];
  ifstream c(argv[2]);
  int words = 0, wrong = 0;
  for (string name, mode, e, w; c >> name >> mode >> e >> w;) {
    U g = parse(e.substr(6));
    bool closed = mode == "cycle";
    words++;
    if (!isCode(w.substr(5), g, closed)) wrong++;
    have[closed].push_back(g);
    if (closed) have[0].push_back(g);  // without its last flip a closed code is a code
  }
  printf("%d words, %d of them wrong\n", words, wrong);
  ifstream d(argv[3]);
  set<pair<bool, U>> cases;
  map<U, set<pair<int, int>>> parts;
  for (string line; getline(d, line);) {
    istringstream s(line);
    string name, n, mode, e, part;
    s >> name >> n >> mode >> e >> part;
    if (n != "8") continue;
    if (part.empty()) cases.insert({mode == "cycle", parse(e)});
    else if (mode == "path") parts[parse(e)].insert({part[0] - '0', part[2] - '0'});
  }
  bool noneMissing = true;
  for (auto& x : parts) {
    U g = x.first;
    int pairs = 0, missing = 0;
    for (int a = 0; a < 8; a++) {
      int now = 1 << a;
      for (int k = 0; k < 254; k++) {
        int next = 0;
        for (int i = 0; i < 28; i++)
          if (g >> i & 1) {
            if (now >> ends[i].first & 1) next |= 1 << ends[i].second;
            if (now >> ends[i].second & 1) next |= 1 << ends[i].first;
          }
        now = next;
      }
      for (int b = 0; b < 8; b++) {
        if (!(now >> b & 1)) continue;
        pairs++;
        array<int, 8> q{0, 1, 2, 3, 4, 5, 6, 7};
        bool found = false;
        do {
          bool symmetry = true;
          for (int i = 0; i < 28 && symmetry; i++) symmetry = (g >> i & 1) == (g >> bitOf[q[ends[i].first]][q[ends[i].second]] & 1);
          if (symmetry) found = x.second.count({q[a], q[b]}) || x.second.count({q[b], q[a]});
        } while (!found && next_permutation(q.begin(), q.end()));
        missing += !found;
      }
    }
    printf("graph in %zu parts: %d pairs of first and last flip, %d missing\n", x.second.size(), pairs, missing);
    if (missing) noneMissing = false;
    else cases.insert({false, g});
  }
  for (auto& x : cases) {
    lack[x.first].push_back(x.second);
    if (!x.first) lack[1].push_back(x.second);  // no code, so no closed code
  }
  bool ok = complete && wrong == 0 && words > 0 && noneMissing;
  for (int m = 0; m < 2; m++) {
    int yes = 0, no = 0, both = 0, neither = 0, differs = 0;
    for (auto& x : all) {
      bool y = false, z = false;
      for (auto& t : table_) {
        U h = image(t, x.g);
        if (!y) for (U g : have[m]) if ((g & ~h) == 0) { y = true; break; }
        if (!z) for (U g : lack[m]) if ((h & ~g) == 0) { z = true; break; }
        if (y && z) break;
      }
      yes += y, no += z, both += y && z, neither += !y && !z, differs += y != x.yes[m];
    }
    printf("%s: %d graphs contain one with a checked word, %d lie in a graph of the case list, both %d, neither %d, different from the table %d\n",
           m ? "closed codes" : "codes", yes, no, both, neither, differs);
    ok = ok && !both && !neither && !differs;
  }
  puts(ok ? "LISTS OK" : "LISTS WRONG");
  return !ok;
}
