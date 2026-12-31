// põe nós e arestas em ordem espacial (Morton)
#include "grafo.h"
int main(){ Grafo g; g.carrega("h/"); size_t n=g.N(), m=g.E(); DIZ("carregado %zu %zu",n,m);
  vector<pair<u64,u32>> o(n); for(size_t i=0;i<n;i++) o[i]={morton(g.nla[i],g.nlo[i]),(u32)i}; sort(o.begin(),o.end()); vector<u32> nv(n); for(size_t i=0;i<n;i++) nv[o[i].second]=i;
  auto perm=[&](auto&v){ auto r=v; for(size_t i=0;i<n;i++) r[i]=v[o[i].second]; v.swap(r); }; perm(g.nla); perm(g.nlo); perm(g.nfl); perm(g.nref); for(auto&x:g.ea) x=nv[x]; for(auto&x:g.eb) x=nv[x]; vector<pair<u64,u32>>().swap(o); vector<u32>().swap(nv);
  // aresta: sempre de quem tem número menor para o maior? não: mantém o sentido (mão única A->B) e ordena pelo nó A
  // vira as arestas de mão única "de B para A" para ficarem A->B
  vector<u8> vir(m,0); for(size_t e=0;e<m;e++) if(g.ow[e]==2){ swap(g.ea[e],g.eb[e]); g.ow[e]=1; vir[e]=1; for(u32 i=0,j=g.pc[e];i+1<j;i++,j--){ swap(g.P[(g.ps[e]+i)*2],g.P[(g.ps[e]+j-1)*2]); swap(g.P[(g.ps[e]+i)*2+1],g.P[(g.ps[e]+j-1)*2+1]); } }
  vector<pair<u64,u32>> p(m); for(size_t e=0;e<m;e++) p[e]={((u64)g.ea[e]<<32)|g.eb[e],(u32)e}; sort(p.begin(),p.end()); vector<u32> ne(m); for(size_t i=0;i<m;i++) ne[p[i].second]=i;
  auto pe=[&](auto&v){ auto r=v; for(size_t i=0;i<m;i++) r[i]=v[p[i].second]; v.swap(r); };
  auto arc=[&](vector<u32>&v){ for(auto&a:v){ u32 e=a>>1; a=ne[e]*2+((a&1)^vir[e]); } }; arc(g.pa); arc(g.pb); arc(g.qa); arc(g.qv); arc(g.qb); arc(g.da);
  { vector<i32> Q; Q.reserve(g.P.size()); vector<u64> q(m); for(size_t i=0;i<m;i++){ u32 e=p[i].second; q[i]=Q.size()/2; Q.insert(Q.end(),g.P.begin()+g.ps[e]*2,g.P.begin()+(g.ps[e]+g.pc[e])*2); } g.P.swap(Q); g.ps.swap(q); }
  pe(g.ea); pe(g.eb); pe(g.en); pe(g.el); pe(g.pc); pe(g.ec); pe(g.em); pe(g.ow); pe(g.spd); pe(g.ef);
  // placas em ordem
  { vector<pair<u32,u32>> d; for(size_t i=0;i<g.da.size();i++) d.push_back({g.da[i],g.dt[i]}); sort(d.begin(),d.end()); for(size_t i=0;i<d.size();i++){ g.da[i]=d[i].first; g.dt[i]=d[i].second; } }
  g.salva("k/"); DIZ("ordenado"); }
