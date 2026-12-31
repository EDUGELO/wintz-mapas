// descobre, por amostragem de caminhos mínimos reais, quais ruas servem de passagem longe das pontas da viagem
#include "grafo.h"
#include <thread>
#include <atomic>
Grafo g; vector<u8> niv; vector<float> R0; // raio local por célula de 0.05 grau
static const int GX=940, GY=820; // lon -75..-28, lat -35..6
static inline int cel(i32 la,i32 lo){ int x=(int)((lo*1e-7+75)/0.05), y=(int)((la*1e-7+35)/0.05); x=max(0,min(GX-1,x)); y=max(0,min(GY-1,y)); return y*GX+x; }
struct Busca { vector<u32> d,par,st; u32 run=0; vector<u64> h; vector<u32> ord; vector<array<i32,8>> ext; vector<u32> pos;
  Busca():d(g.E()*2),par(g.E()*2),st(g.E()*2,0),pos(g.E()*2){}
  void push(u32 k,u32 a){ h.push_back(((u64)k<<32)|a); push_heap(h.begin(),h.end(),greater<u64>()); }
  void rel(u32 a,u32 k,u32 p){ if(st[a]==run&&d[a]<=k) return; st[a]=run; d[a]=k; par[a]=p; push(k,a); }
  // expande a partir da aresta s até o raio Rkm; so = nível mínimo de rua permitido
  void roda(u32 s,double Rkm,int so,bool semTerra){ run++; h.clear(); ord.clear(); double la0=g.nla[g.ea[s]]*1e-7, lo0=g.nlo[g.ea[s]]*1e-7, kx=mxlat(la0)/1000, ky=110.574; double R2=Rkm*Rkm;
    auto cus=[&](u32 e)->u32{ u32 c=g.tds[e]; if(semTerra&&(g.ef[e]&F_TERRA)) c*=3; return c; };
    if(g.pode(s*2)) rel(s*2,cus(s)/2,UINT_MAX); if(g.pode(s*2+1)) rel(s*2+1,cus(s)/2,UINT_MAX);
    while(!h.empty()){ pop_heap(h.begin(),h.end(),greater<u64>()); u64 t=h.back(); h.pop_back(); u32 a=(u32)t, k=t>>32; if(d[a]!=k||st[a]!=run) continue; if(pos_ok(a)) continue; pos[a]=ord.size(); ord.push_back(a); u32 v=g.fim(a); double x=(g.nlo[v]*1e-7-lo0)*kx, y=(g.nla[v]*1e-7-la0)*ky; if(x*x+y*y>R2) continue;
      u32 o=g.off[v], f=g.off[v+1]; bool beco=f-o==1; for(u32 i=o;i<f;i++){ u32 b=g.adj[i]; if((b>>1)==(a>>1)&&!beco) continue; if(!g.pode(b)||niv[b>>1]<so) continue; if(g.proibido(a,b,v)) continue; rel(b,k+g.vira(a,b,v)+cus(b>>1)+(beco?200:0),a); } } }
  bool pos_ok(u32 a){ return false; }
  // marca as arestas que ficam no meio de caminhos longos
  size_t marca(u32 s,double rs,double rt,u8 alvo){ size_t n=ord.size(); ext.resize(n); double la0=g.nla[g.ea[s]]*1e-7, lo0=g.nlo[g.ea[s]]*1e-7, kx=mxlat(la0)/1000, ky=110.574; for(size_t i=0;i<n;i++){ u32 v=g.fim(ord[i]); i32 a=g.nla[v], b=g.nlo[v]; ext[i]={a,b,a,b,a,b,a,b}; } size_t m=0; // [minla][maxla][minlo][maxlo]
    for(size_t i=n;i-->0;){ u32 a=ord[i]; auto&E=ext[i]; u32 v=g.ini(a); double x=(g.nlo[v]*1e-7-lo0)*kx, y=(g.nla[v]*1e-7-la0)*ky; if(x*x+y*y>rs*rs){ double best=0; for(int q=0;q<4;q++){ double X=(E[q*2+1]-(i64)g.nlo[v])*1e-7*kx, Y=(E[q*2]-(i64)g.nla[v])*1e-7*ky; best=max(best,X*X+Y*Y); } if(best>rt*rt&&niv[a>>1]<alvo){ niv[a>>1]=alvo; m++; } }
      u32 p=par[a]; if(p!=UINT_MAX){ auto&F=ext[pos[p]]; if(E[0]<F[0]){F[0]=E[0];F[1]=E[1];} if(E[2]>F[2]){F[2]=E[2];F[3]=E[3];} if(E[5]<F[5]){F[4]=E[4];F[5]=E[5];} if(E[7]>F[7]){F[6]=E[6];F[7]=E[7];} } } return m; }
};
int main(int argc,char**argv){ int n1=atoi(argv[1]), n2=atoi(argv[2]); string SAI=argc>3?argv[3]:"k/niv.bin", ENT=argc>4?argv[4]:""; int SEM=argc>5?atoi(argv[5]):0; g.carrega("k/"); g.prepara(); vector<i32>().swap(g.P); size_t m=g.E(); DIZ("pronto %zu arestas",m);
  // raio local: distância que junta 40 mil arestas
  { vector<u32> c(GX*GY,0); for(size_t e=0;e<m;e++) c[cel(g.nla[g.ea[e]],g.nlo[g.ea[e]])]++; R0.assign(GX*GY,30); vector<pair<float,u32>> an; for(int y=-6;y<=6;y++) for(int x=-6;x<=6;x++) an.push_back({hypotf(x,y)*5.4f,0}); for(int y=0;y<GY;y++) for(int x=0;x<GX;x++){ vector<pair<float,u32>> l; for(int j=-6;j<=6;j++) for(int i=-6;i<=6;i++){ int X=x+i,Y=y+j; if(X<0||Y<0||X>=GX||Y>=GY) continue; u32 q=c[Y*GX+X]; if(q) l.push_back({hypotf(i,j)*5.4f+1.5f,q}); } sort(l.begin(),l.end()); u64 s=0; for(auto&p:l){ s+=p.second; if(s>=40000){ R0[y*GX+x]=min(30.f,max(5.f,p.first)); break; } } } grava("k/r0.bin",R0); }
  if(ENT.size()) niv=le<u8>(ENT); else niv.assign(m,0); size_t c1=0; for(size_t e=0;e<m;e++){ if(g.ec[e]<=4||g.ec[e]==11) { niv[e]=max<u8>(niv[e],1); c1++; } } DIZ("nivel 1 por classe %zu",c1);
  auto fase=[&](int n,int so,u8 alvo,const char*nome){ atomic<int> prox(0); atomic<size_t> novas(0), lab(0); mutex mu; vector<thread> T; for(int t=0,nt=max(2u,thread::hardware_concurrency());t<nt;t++) T.emplace_back([&,t]{ Busca b; mt19937_64 rg(12345+t*77+alvo*1000+SEM*100003ull); while(true){ int i=prox++; if(i>=n) break; u32 s; do s=rg()%m; while(niv[s]<so||(g.ef[s]&(F_PEQ|F_BALSA))); double r=R0[cel(g.nla[g.ea[s]],g.nlo[g.ea[s]])]; double rs=alvo==1?r:max(40.0,2.5*r); b.roda(s,3.0*rs,so,i%10>=7); novas+=b.marca(s,0.85*rs,0.8*rs,alvo); lab+=b.ord.size(); if(i%(n/20)==0){ lock_guard<mutex> l(mu); DIZ("%s %d/%d novas %zu rotulos medios %zu",nome,i,n,(size_t)novas,(size_t)lab/(i+1)); novas=0; if(i%(n/5)==0){ grava(SAI+".tmp",niv); rename((SAI+".tmp").c_str(),SAI.c_str()); } } } }); for(auto&t:T) t.join(); };
  fase(n1,0,1,"nivel1"); { size_t c=0; for(u8 x:niv) c+=x>=1; DIZ("nivel>=1: %zu",c); }
  for(size_t e=0;e<m;e++) if(g.ec[e]<=2&&!(g.ef[e]&F_PEQ)) niv[e]=2; fase(n2,1,2,"nivel2"); { size_t c=0; for(u8 x:niv) c+=x>=2; DIZ("nivel 2: %zu",c); } grava(SAI,niv); }
