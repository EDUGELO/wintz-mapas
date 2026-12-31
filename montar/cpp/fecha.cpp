// fecha os buracos do nível 2: ligações curtas entre duas estradas principais que a amostragem não pegou
// uso: fecha entrada.bin saida.bin
#include "grafo.h"
#include <thread>
#include <atomic>
Grafo g; vector<u8> niv;
struct Mini { vector<pair<u32,u32>> h; unordered_map<u32,u32> d,pai;                     // Dijkstra pequeno, por nó, em metros*10
  void zera(){ h.clear(); d.clear(); pai.clear(); }
  void rel(u32 v,u32 k,u32 a){ auto it=d.find(v); if(it!=d.end()&&it->second<=k) return; d[v]=k; pai[v]=a; h.push_back({k,v}); push_heap(h.begin(),h.end(),greater<>()); }
  bool tira(u32&k,u32&v){ while(!h.empty()){ pop_heap(h.begin(),h.end(),greater<>()); auto t=h.back(); h.pop_back(); if(d[t.second]==t.first){ k=t.first; v=t.second; return true; } } return false; }
};
int main(int argc,char**argv){ g.carrega("k/"); g.prepara(); vector<i32>().swap(g.P); size_t m=g.E(), n=g.N(); niv=le<u8>(argv[1]); DIZ("%zu ruas",m);
  size_t c0=0; for(size_t e=0;e<m;e++){ if(g.ec[e]==3&&!(g.ef[e]&(F_URB|F_PEQ))&&niv[e]<2){ niv[e]=2; c0++; } } DIZ("estradas secundarias fora da cidade: +%zu",c0);
  for(int volta=0;volta<3;volta++){
    vector<u8> t2(n,0); for(size_t e=0;e<m;e++) if(niv[e]==2) t2[g.ea[e]]=t2[g.eb[e]]=1;
    auto cand=[&](u32 e){ if(niv[e]==2||(g.ef[e]&(F_PEQ|F_PRIV|F_PORTEIRA|F_BALSA))) return false; return g.ec[e]<=4||(g.ef[e]&(F_LINK|F_ROT)); };
    vector<u32> nos; for(size_t v=0;v<n;v++) if(t2[v]){ bool c=false; for(u32 i=g.off[v];i<g.off[v+1];i++) if(cand(g.adj[i]>>1)&&g.pode(g.adj[i])) c=true; if(c) nos.push_back(v); }
    atomic<size_t> prox(0), casos(0); vector<vector<u32>> sai(2); vector<thread> T;
    for(int t=0;t<2;t++) T.emplace_back([&,t]{ Mini A,B; while(true){ size_t q=prox.fetch_add(256); if(q>=nos.size()) break; for(size_t z=q;z<min(q+256,nos.size());z++){ u32 v=nos[z]; bool urb=false; for(u32 i=g.off[v];i<g.off[v+1];i++) if(g.ef[g.adj[i]>>1]&F_URB) urb=true;
        u32 lim=urb?3000:6000; A.zera(); A.rel(v,0,UINT_MAX); u32 k,x; vector<pair<u32,u32>> achou;                       // por ruas candidatas, até outra estrada principal
        while(A.tira(k,x)){ if(x!=v&&t2[x]){ achou.push_back({x,k}); continue; } for(u32 i=g.off[x];i<g.off[x+1];i++){ u32 a=g.adj[i]; if(!g.pode(a)||!cand(a>>1)) continue; u32 w=k+g.el[a>>1]; if(w<=lim) A.rel(g.fim(a),w,a); } }
        if(achou.empty()) continue; u32 mx=0; for(auto&p:achou) mx=max(mx,p.second); B.zera(); B.rel(v,0,UINT_MAX); unordered_map<u32,u32> R; u32 raio=mx+(urb?8000:12000);        // já dá para chegar só pelas principais?
        while(B.tira(k,x)){ R[x]=k; for(u32 i=g.off[x];i<g.off[x+1];i++){ u32 a=g.adj[i]; if(!g.pode(a)||niv[a>>1]!=2) continue; u32 w=k+g.el[a>>1]; if(w<=raio) B.rel(g.fim(a),w,a); } }
        for(auto&p:achou){ auto it=R.find(p.first); if(it!=R.end()&&it->second<=p.second+(urb?8000:12000)) continue; casos++; u32 w=p.first; while(w!=v){ u32 a=A.pai[w]; sai[t].push_back(a>>1); w=g.ini(a); } } } } });
    for(auto&t:T) t.join(); size_t nov=0; for(auto&s:sai) for(u32 e:s) if(niv[e]<2){ niv[e]=2; nov++; } DIZ("volta %d: %zu nos olhados, %zu buracos, +%zu ruas",volta,nos.size(),(size_t)casos,nov); if(!nov) break; }
  size_t c=0; for(u8 x:niv) c+=x==2; DIZ("nivel 2: %zu",c); grava(argv[2],niv); }
