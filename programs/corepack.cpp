// corepack: byte-exact recoding of drat-trim's text core proof (-l output) for a general compressor.
//   corepack e < x.core > x.cbin        corepack d < x.cbin > x.core
// Additions: literal count, first literal, the rest as zigzag varint gaps in |x| order as printed.
// Deletions: "how many additions ago" when the clause equals an earlier live added clause, else spelled out.
// Losslessness is never assumed: callers compare sha256.
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <unordered_map>
using namespace std;
typedef vector<unsigned char> V;
static void put(V&v,uint64_t x){while(x>127){v.push_back((x&127)|128);x>>=7;}v.push_back(x);}
static uint64_t code(int64_t x){return x<0?(uint64_t)(-x)*2+1:(uint64_t)x*2;}        // variable*2 + sign
static int64_t uncode(uint64_t x){return x&1?-(int64_t)(x/2):(int64_t)(x/2);}
static uint64_t zz(int64_t x){return x<0?(uint64_t)(-x)*2-1:(uint64_t)x*2;}
static int64_t uz(uint64_t x){return x&1?-(int64_t)((x+1)/2):(int64_t)(x/2);}
static string in(){string s;char b[1<<16];size_t n;while((n=fread(b,1,sizeof b,stdin))>0)s.append(b,n);return s;}
static void die(const char*m){fprintf(stderr,"corepack: %s\n",m);exit(2);}
enum{NS=5};
int main(int c,char**a){
  if(c!=2)die("usage: corepack e|d"); string s=in();
  if(a[1][0]=='e'){
    V S[NS]; unordered_map<string,vector<uint64_t>> live; uint64_t adds=0; size_t p=0;   // S: tag/len, first, second, gaps, deletion refs
    while(p<s.size()){
      size_t e=s.find('\n',p); if(e==string::npos)die("no final newline"); string l=s.substr(p,e-p); p=e+1;
      bool d=l.size()>1&&l[0]=='d'&&l[1]==' '; string body=d?l.substr(2):l;
      if(d){auto it=live.find(body); if(it!=live.end()&&!it->second.empty()){put(S[0],1);put(S[4],adds-it->second.back());it->second.pop_back();continue;}}
      vector<int64_t> x; const char*q=body.c_str(); bool z=false; string chk;
      while(*q){char*r;int64_t k=strtoll(q,&r,10);if(r==q)die("bad token");if(!k){z=true;chk+="0";q=r;break;}x.push_back(k);chk+=to_string(k)+" ";q=r;if(*q==' ')q++;}
      if(!z||*q||chk!=body)die("line not canonical");
      put(S[0],x.size()*4+(d?2:0)); int64_t prev=0;
      for(size_t i=0;i<x.size();i++){int64_t v=code(x[i]); if(i==0)put(S[1],v);else put(S[i==1?2:3],zz(v-prev)); prev=v;}
      if(!d){live[body].push_back(adds);adds++;}
    }
    for(V&v:S){uint64_t n=v.size();fwrite(&n,8,1,stdout);} for(V&v:S)fwrite(v.data(),1,v.size(),stdout);
  }else{
    if(s.size()<8*NS)die("short file"); uint64_t n[NS],t=8*NS;memcpy(n,s.data(),8*NS);const unsigned char*q[NS];
    for(int i=0;i<NS;i++){q[i]=(const unsigned char*)s.data()+t;t+=n[i];} if(t!=s.size())die("bad lengths");
    auto get=[&](int k){uint64_t x=0;int sh=0;for(;;){unsigned char b=*q[k]++;x|=(uint64_t)(b&127)<<sh;if(b<128)return x;sh+=7;}};
    const unsigned char*e=q[0]+n[0]; vector<string> added; string o;
    while(q[0]<e){uint64_t h=get(0); if(h==1){uint64_t r=get(4); if(!r||r>added.size())die("bad reference"); o+="d "+added[added.size()-r]+"\n";}
      else{uint64_t m=h/4; string b; int64_t prev=0; for(uint64_t i=0;i<m;i++){int64_t v=i==0?(int64_t)get(1):prev+uz(get(i==1?2:3)); prev=v; b+=to_string(uncode(v))+" ";} b+="0";
        o+=(h&2?"d ":"")+b+"\n"; if(!(h&2))added.push_back(b);}
      if(o.size()>1<<20){fwrite(o.data(),1,o.size(),stdout);o.clear();}}
    fwrite(o.data(),1,o.size(),stdout);
  }
}
