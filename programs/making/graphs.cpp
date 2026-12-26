// All graphs on n<=8 vertices up to isomorphism by adding a vertex; canonical form = min adjacency mask over all
// permutations respecting a sorted vertex invariant. Prints connected ones: id name edges. Counts go to stderr.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <numeric>
#include <set>
#include <vector>
using namespace std; typedef unsigned U; typedef vector<int> V;
static int id[8][8];
static U canon(U g,int n){ int a[8]={0}; for(int i=0;i<n;i++)for(int j=0;j<i;j++)if(g>>id[i][j]&1){a[i]|=1<<j;a[j]|=1<<i;}
  vector<long> k(n); for(int i=0;i<n;i++){ int tr=0; long s=0; for(int j=0;j<n;j++)if(a[i]>>j&1){tr+=__builtin_popcount(a[i]&a[j]); long d=__builtin_popcount(a[j]); s+=d*d*d;} k[i]=__builtin_popcount(a[i])*10000000L+tr*100000L+s; }
  V p(n); iota(p.begin(),p.end(),0); sort(p.begin(),p.end(),[&](int x,int y){return k[x]<k[y];}); U best=~0u; vector<pair<int,int>> bl;
  for(int i=0;i<n;){int j=i;while(j<n&&k[p[j]]==k[p[i]])j++;bl.push_back({i,j});sort(p.begin()+i,p.begin()+j);i=j;}
  while(true){ U m=0; for(int i=0;i<n;i++)for(int j=0;j<i;j++)if(a[p[i]]>>p[j]&1)m|=1u<<id[i][j]; best=min(best,m);
    size_t b=0; for(;b<bl.size();b++) if(next_permutation(p.begin()+bl[b].first,p.begin()+bl[b].second))break; if(b==bl.size())break; }
  return best; }
int main(int c,char**v){ int n=atoi(v[1]),t=0; for(int i=0;i<8;i++)for(int j=0;j<i;j++)id[i][j]=id[j][i]=t++;
  set<U> S={0}; for(int m=2;m<=n;m++){ set<U> R; for(U g:S)for(U x=0;x<(1u<<(m-1));x++)R.insert(canon(g|x<<(m-1)*(m-2)/2,m)); S=R; fprintf(stderr,"n=%d graphs=%zu\n",m,S.size()); }
  int q=0; vector<U> con; for(U g:S){ int a[8]={0}; for(int i=0;i<n;i++)for(int j=0;j<i;j++)if(g>>id[i][j]&1){a[i]|=1<<j;a[j]|=1<<i;} int r=1; for(int k=0;k<n;k++)for(int i=0;i<n;i++)if(r>>i&1)r|=a[i]; if(r==(1<<n)-1)con.push_back(g); }
  fprintf(stderr,"connected=%zu\n",con.size());
  // also print all one-edge-deleted connected subgraphs, for the spanning-subgraph order
  set<U> cs(con.begin(),con.end()); FILE*f=fopen(v[2],"w"); for(U g:con){ printf("g%u %d ",g,n); bool fi=true; for(int i=0;i<n;i++)for(int j=0;j<i;j++)if(g>>id[i][j]&1){printf("%s%d-%d",fi?"":",",j,i);fi=false;} printf("\n");
    fprintf(f,"g%u",g); set<U> d; for(int e=0;e<n*(n-1)/2;e++)if(g>>e&1){U h=canon(g^(1u<<e),n); if(cs.count(h))d.insert(h);} for(U h:d)fprintf(f," g%u",h); fprintf(f,"\n"); }
}
