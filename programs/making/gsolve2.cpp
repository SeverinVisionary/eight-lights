// G-compatible Gray codes: SAT (CaDiCaL) + lazy connectivity cuts copied under Aut(G) x translations.
// Reads lines "name n mode a-b,a-b,..." on stdin (mode cycle|path). Options: -t sec per case, -s seed,
// -c image cap per component, -z size: components up to this size get 4x the cap, -d DIR dump CNF+cuts
// on UNSAT, -w wlog off, -x no cuts at all (negative control), -v progress.
// cycle: Hamilton cycle of Q_n, both directions at each vertex adjacent in G ("strongly G-compatible").
// path : Hamilton path, vertex 0 is one end (WLOG translation), interior turns adjacent in G ("G-compatible").
// Cycle clause (-y 1): the edges of a closed component are not all chosen. -p L preloads all legal cycles of length<=L.
// Optional 5th token d1:d2 (path): first flip is d1, last flip is d2 (a cube; the WLOG orbit units are then off).
// -u: CaDiCaL 'unsat' preset.
// WLOG(cycle): a bridge {a,b} of G is crossed by any closed walk visiting all vertices of G, so some cube
//   vertex uses {a,b}; translate it to 0. WLOG(path): first direction is an Aut(G)-orbit representative.
// Cut for a vertex set K (0<|K|<2^n): some chosen edge leaves K. True for every K, so every image is valid.
#include "cadical.hpp"
#include <algorithm>
#include <array>
#include <bitset>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <unordered_set>
#include <vector>
using namespace std;
typedef bitset<512> Set; typedef vector<int> V;
static double now(){ return clock()/(double)CLOCKS_PER_SEC; }
struct Stop: CaDiCaL::Terminator { double end; bool terminate() override { return now()>end; } };
int main(int ac,char**av){
  double T=60; int seed=0,cap=2048,zall=24; string dump; int cyc=1,pre=0; bool uns=false; bool wl=true,nocut=false,verb=false;
  for(int i=1;i<ac;i++){ string a=av[i];
    if(a=="-t")T=atof(av[++i]); else if(a=="-s")seed=atoi(av[++i]); else if(a=="-c")cap=atoi(av[++i]);
    else if(a=="-z")zall=atoi(av[++i]); else if(a=="-d")dump=av[++i]; else if(a=="-w")wl=false; else if(a=="-u")uns=true; else if(a=="-y")cyc=atoi(av[++i]); else if(a=="-p")pre=atoi(av[++i]);
    else if(a=="-x")nocut=true; else if(a=="-v")verb=true; }
  string line; while(getline(cin,line)){ if(line.empty()||line[0]=='#') continue;
    stringstream ss(line); string name,mode,es; int n; string split; ss>>name>>n>>mode>>es>>split; bool path=mode=="path";
    vector<vector<char>> A(n,vector<char>(n,0)); replace(es.begin(),es.end(),',',' '); replace(es.begin(),es.end(),'-',' ');
    vector<pair<int,int>> E; { stringstream s2(es); int a,b; while(s2>>a>>b){A[a][b]=A[b][a]=1;E.push_back({a,b});} }
    int N=1<<n,c=0; vector<V> cl; vector<array<int,9>> ev(N); V z(N,0);
    for(int x=0;x<N;x++)for(int d=0;d<n;d++) if(!(x>>d&1)) ev[x][d]=ev[x|1<<d][d]=++c;
    int ce=c; vector<V> aut; { V p(n); iota(p.begin(),p.end(),0); do{ bool ok=true; for(auto&e:E) if(!A[p[e.first]][p[e.second]]){ok=false;break;} if(ok)aut.push_back(p);}while(next_permutation(p.begin(),p.end())); }
    if(path){ V zs; for(int x=0;x<N;x++) if(__builtin_parity(x)) zs.push_back(z[x]=++c); cl.push_back(zs);
      for(size_t i=0;i<zs.size();i++)for(size_t j=0;j<i;j++) cl.push_back({-zs[i],-zs[j]}); }
    for(int x=0;x<N;x++){ V e(n); for(int d=0;d<n;d++)e[d]=ev[x][d]; cl.push_back(e);
      if(path&&x==0){ for(int a=0;a<n;a++)for(int b=0;b<a;b++)cl.push_back({-e[a],-e[b]}); continue; }
      if(z[x]) for(int a=0;a<n;a++)for(int b=0;b<a;b++)cl.push_back({-z[x],-e[a],-e[b]});
      for(int a=0;a<n;a++){ V q={-e[a]}; if(z[x])q.push_back(z[x]);
        for(int b=0;b<n;b++) if(A[a][b])q.push_back(e[b]); cl.push_back(q);
        for(int b=0;b<a;b++){ if(!A[a][b])cl.push_back({-e[a],-e[b]});
          for(int k=0;k<b;k++) if(A[a][b]&&A[b][k]&&A[a][k])cl.push_back({-e[a],-e[b],-e[k]}); } } }
    if(!split.empty()){ int d1=split[0]-'0',d2=split[2]-'0'; name+="_"+split.substr(0,1)+split.substr(2,1); cl.push_back({ev[0][d1]}); for(int x=0;x<N;x++)if(z[x])cl.push_back({-z[x],ev[x][d2]}); }
    if(wl&&split.empty()){ if(path){ for(int d=0;d<n;d++){ int r=d; for(auto&p:aut)r=min(r,p[d]); if(r<d)cl.push_back({-ev[0][d]}); } }
      else for(auto&e:E){ unsigned R=1u<<e.first; for(int k=0;k<n;k++)for(int a=0;a<n;a++)if(R>>a&1)for(int b=0;b<n;b++)
            if(A[a][b]&&!(a==e.first&&b==e.second)&&!(a==e.second&&b==e.first))R|=1u<<b;
          if(!(R>>e.second&1)){ cl.push_back({ev[0][e.first]}); cl.push_back({ev[0][e.second]}); break; } } }
    CaDiCaL::Solver s; s.set("quiet",1); if(uns)s.configure("unsat"); s.set("seed",seed); Stop st; double t0=now(); st.end=t0+T; s.connect_terminator(&st);
    for(auto&q:cl){ for(int l:q)s.add(l); s.add(0); }
    vector<V> tab; for(auto&p:aut){ V t(N,0); for(int x=0;x<N;x++)for(int i=0;i<n;i++)if(x>>i&1)t[x]|=1<<p[i]; tab.push_back(t); }
    mt19937 rng(seed+1); long budget=0; unordered_set<Set> seen; vector<Set> cuts; set<V> cycs;
    auto addcyc=[&](V q){ sort(q.begin(),q.end()); if(!cycs.insert(q).second)return; for(int l:q)s.add(-l); s.add(0); };
    if(pre&&!nocut){ // all direction words of legal closed walks without repeated vertex, smallest vertex = start after translation
      V w; vector<char> used(N,0); vector<V> words; auto rec=[&](auto&&self,int x)->void{
        if(!w.empty()&&x==0){ if(w.size()>=4&&w.back()!=w[0]&&A[w.back()][w[0]]) words.push_back(w); return; }
        if((int)w.size()+__builtin_popcount(x)>=pre+ (x==0)) { if(w.size()) return; }
        for(int d=0;d<n;d++){ if(!w.empty()&&!A[w.back()][d])continue; int y=x^1<<d; if(y&&used[y])continue; if(y==0&&w.size()<3)continue;
          if((int)w.size()+1+__builtin_popcount(y)>pre)continue; used[y]=1; w.push_back(d); self(self,y); w.pop_back(); if(y)used[y]=0; } };
      rec(rec,0); for(auto&u:words)for(int t=0;t<N;t++){ V q; int x=t; for(int d:u){q.push_back(ev[x][d]);x^=1<<d;} addcyc(q);}
      if(verb)fprintf(stderr,"preloaded %zu cycles\n",cycs.size()); } int it=0,best=9999; string res="TIMEOUT",word; double tc=0;
    while(true){ it++; int r=s.solve(); if(r==20){res="UNSAT";break;} if(r!=10)break;
      vector<char> on(c+1); for(int v=1;v<=c;v++)on[v]=s.val(v)>0;
      vector<char> vis(N,0); vector<V> comp; for(int r0=0;r0<N;r0++)if(!vis[r0]){ V k={r0}; vis[r0]=1; for(size_t i=0;i<k.size();i++)for(int d=0;d<n;d++){int y=k[i]^1<<d; if(on[ev[k[i]][d]]&&!vis[y]){vis[y]=1;k.push_back(y);}} comp.push_back(k); }
      best=min(best,(int)comp.size());
      if(verb&&(it%10==0||now()-t0>30)) { V z2; for(auto&k:comp)z2.push_back(k.size()); sort(z2.begin(),z2.end()); fprintf(stderr,"%s %s %.0fs it=%d comps=%zu best=%d min=%d cuts=%zu\n",name.c_str(),mode.c_str(),now()-t0,it,comp.size(),best,z2[0],cuts.size()); }
      if(comp.size()==1||nocut){ res=comp.size()==1?"FOUND":"SAT-DISCONNECTED"; if(comp.size()==1){ int x=0,pr=-1; for(int i=0;i<N-(path?1:0);i++){ for(int d=0;d<n;d++)if(on[ev[x][d]]&&d!=pr){word+=char('0'+d);x^=1<<d;pr=d;break;} } } break; }
      double tq=now(); budget=60000; sort(comp.begin(),comp.end(),[](const V&a,const V&b){return a.size()<b.size();}); for(auto&k:comp){ if((int)k.size()>N/2)continue; long tot=(long)aut.size()*N;
        long lim=(int)k.size()<=zall?4L*cap:cap; lim=max(1L,min(lim,budget)); bool all=tot<=lim; long m=all?tot:lim; budget-=m;
        for(long i=0;i<m;i++){ long g=all?i:(i==0?0:rng()%tot); auto&tt=tab[g/N]; int t=g%N; Set S; for(int x:k)S[tt[x]^t]=1;
          if(!all&&i==0){S.reset();for(int x:k)S[x]=1;}
          if(cyc){ V q; bool closed=true; for(int x:k){int dg=0; for(int d=0;d<n;d++)if(on[ev[x][d]])dg++; if(dg!=2){closed=false;break;}}
            if(closed){ auto&pp=aut[g/N]; if(!all&&i==0) for(int x:k){for(int d=0;d<n;d++)if(on[ev[x][d]]&&!(x>>d&1))q.push_back(ev[x][d]);}
              else for(int x:k)for(int d=0;d<n;d++)if(on[ev[x][d]]&&!(x>>d&1))q.push_back(ev[tt[x]^t][pp[d]]); addcyc(q);} }
          if(!seen.insert(S).second)continue; cuts.push_back(S);
          for(int x=0;x<N;x++)if(S[x])for(int d=0;d<n;d++)if(!S[x^1<<d])s.add(ev[x][d]); s.add(0); } } tc+=now()-tq; }
    printf("%s %s %s it=%d best=%d cuts=%zu cycs=%zu aut=%zu cpu=%.2f cutcpu=%.2f word=%s\n",name.c_str(),mode.c_str(),res.c_str(),it,best,cuts.size(),cycs.size(),aut.size(),now()-t0,tc,word.empty()?"-":word.c_str()); fflush(stdout);
    if(res=="UNSAT"&&!dump.empty()){ string b=dump+"/"+name+"_"+mode; ofstream f(b+".cnf"),g(b+".cuts"); f<<"p cnf "<<c<<" "<<cl.size()+cuts.size()+cycs.size()<<"\n"; { ofstream h(b+".cycs"); for(auto&q:cycs){for(int l:q)h<<l<<" ";h<<"\n";} }
      for(auto&q:cl){for(int l:q)f<<l<<" ";f<<"0\n";} for(auto&q:cycs){for(int l:q)f<<-l<<" ";f<<"0\n";} for(auto&S:cuts){ for(int x=0;x<N;x++)if(S[x]){g<<x<<" ";for(int d=0;d<n;d++)if(!S[x^1<<d])f<<ev[x][d]<<" ";} f<<"0\n";g<<"\n"; } }
    (void)ce; }
}
