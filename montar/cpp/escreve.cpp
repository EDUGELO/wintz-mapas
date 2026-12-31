// grava o arquivo nacional de rotas (formato WRT2): blocos comprimidos + malha de longa distância
#include "grafo.h"
#include <zlib.h>
struct Buf { vector<u8> d; void b(u32 x){ d.push_back((u8)x); } void v(u64 x){ while(x>=128){ d.push_back((u8)(x|128)); x>>=7; } d.push_back((u8)x); } void z(i64 x){ v(((u64)x<<1)^(u64)(x>>63)); } };
static vector<u8> comprime(const vector<u8>&s,int nivel=9){ z_stream z{}; deflateInit2(&z,nivel,Z_DEFLATED,-15,9,Z_DEFAULT_STRATEGY); vector<u8> o(deflateBound(&z,s.size())+16); z.next_in=(Bytef*)s.data(); z.avail_in=s.size(); z.next_out=o.data(); z.avail_out=o.size(); int r=deflate(&z,Z_FINISH); if(r!=Z_STREAM_END){ fprintf(stderr,"deflate %d\n",r); exit(1);} o.resize(z.total_out); deflateEnd(&z); return o; }
int main(int argc,char**argv){ string K=argc>1?argv[1]:"k/", SAI=argc>2?argv[2]:"rotas_br.wrt", TXT=argc>3?argv[3]:"g/", nomeReg=argc>4?argv[4]:"Brasil"; u32 data=argc>5?atoi(argv[5]):20261216;
  Grafo g; g.carrega(K); auto niv=le<u8>(K+"niv.bin"); auto r0=le<float>("k/r0.bin"); Map<u32> toff(TXT+"txt_off.bin"); Map<char> tdat(TXT+"txt.bin"); auto txt=[&](u32 i){ return string(tdat.p+toff[i],tdat.p+toff[i+1]); };
  // faixas (opcional): arco -> texto
  vector<u32> fxA,fxT; { Map<u32> a(K+"fx_a.bin",true), t(K+"fx_t.bin",true); fxA.assign(a.p,a.p+a.n); fxT.assign(t.p,t.p+t.n); }
  size_t n=g.N(), m=g.E(); DIZ("nos %zu arestas %zu",n,m); for(auto&x:niv) if(x>2) x=2;
  // ---- blocos: folhas de quadtree com até MAXE arestas ----
  const size_t MAXE=6000; vector<u64> cod(n); for(size_t i=0;i<n;i++) cod[i]=morton(g.nla[i],g.nlo[i]); vector<u32> eo(n+1,0); for(size_t e=0;e<m;e++) eo[g.ea[e]+1]++; for(size_t i=0;i<n;i++) eo[i+1]+=eo[i];
  struct Fol{ u64 c; int s; u32 n0,n1; }; vector<Fol> fol; { vector<pair<u64,int>> st; for(i64 q=(1<<(2*9))-1;q>=0;q--) st.push_back({(u64)q<<(2*23),23}); while(!st.empty()){ auto [c,s]=st.back(); st.pop_back(); u64 f=c+(1ull<<(2*s)); u32 a=lower_bound(cod.begin(),cod.end(),c)-cod.begin(), b=f==0?n:lower_bound(cod.begin(),cod.end(),f)-cod.begin(); if(a==b) continue; if(eo[b]-eo[a]>MAXE&&s>16){ for(int q=3;q>=0;q--) st.push_back({c+((u64)q<<(2*(s-1))),s-1}); } else fol.push_back({c,s,a,b}); } }
  size_t nT=fol.size(); DIZ("blocos %zu",nT); vector<u32> tn(n); for(size_t t=0;t<nT;t++) for(u32 i=fol[t].n0;i<fol[t].n1;i++) tn[i]=t;
  // ---- numeração final: em cada bloco, primeiro o que é de passagem ----
  vector<u8> cam(n,1); for(size_t e=0;e<m;e++) if(niv[e]>=1){ cam[g.ea[e]]=0; cam[g.eb[e]]=0; }
  vector<u32> nn(n), vn(n); vector<u32> nA(nT,0); { u32 k=0; for(size_t t=0;t<nT;t++){ for(int L=0;L<2;L++) for(u32 i=fol[t].n0;i<fol[t].n1;i++) if(cam[i]==L){ vn[k]=i; nn[i]=k++; if(!L) nA[t]++; } } }
  auto pn=[&](auto&v){ auto r=v; for(size_t i=0;i<n;i++) r[i]=v[vn[i]]; v.swap(r); }; pn(g.nla); pn(g.nlo); pn(g.nfl); pn(g.nref); pn(tn); pn(cam); for(auto&x:g.ea) x=nn[x]; for(auto&x:g.eb) x=nn[x];
  vector<u32> fN(nT+1,0), fE(nT+1,0), eA(nT,0); for(size_t t=0;t<nT;t++) fN[t+1]=fol[t].n1;
  { vector<tuple<u32,u8,u32,u32,u32>> o(m); for(size_t e=0;e<m;e++) o[e]={tn[g.ea[e]],(u8)(niv[e]>=1?0:1),g.ea[e],g.eb[e],(u32)e}; sort(o.begin(),o.end()); vector<u32> ve(m),ne(m); for(size_t i=0;i<m;i++){ ve[i]=get<4>(o[i]); ne[ve[i]]=i; fE[get<0>(o[i])+1]++; if(!get<1>(o[i])) eA[get<0>(o[i])]++; } for(size_t t=0;t<nT;t++) fE[t+1]+=fE[t]; vector<tuple<u32,u8,u32,u32,u32>>().swap(o);
    auto pe=[&](auto&v){ auto r=v; for(size_t i=0;i<m;i++) r[i]=v[ve[i]]; v.swap(r); }; pe(g.ea); pe(g.eb); pe(g.en); pe(g.el); pe(g.pc); pe(g.ps); pe(g.ec); pe(g.em); pe(g.ow); pe(g.spd); pe(g.ef); pe(niv);
    auto arc=[&](vector<u32>&v){ for(auto&a:v) a=ne[a>>1]*2+(a&1); }; arc(g.pa); arc(g.pb); arc(g.qa); arc(g.qv); arc(g.qb); arc(g.da); arc(fxA); }
  g.prepara(); DIZ("numerado");
  // semáforo/temP no byte do nó; via
  vector<u8> info(n); for(size_t i=0;i<n;i++) info[i]=g.nd[i]|(g.nref[i]?64:0)|(g.temP[i]?128:0);
  for(u32 a:g.qv) info[g.fim(a)]|=128;
  auto Q=[&](i32 a,i64 desl)->i32{ return (i32)(((i64)a+desl+25)/50); }; auto qx=[&](i32 lo){ return Q(lo,1800000000ll); }; auto qy=[&](i32 la){ return Q(la,900000000ll); };
  // ---- arestas que passam por outros blocos ----
  vector<u64> ini(nT); for(size_t t=0;t<nT;t++) ini[t]=fol[t].c; auto bloco=[&](i32 la,i32 lo)->int{ u64 c=morton(la,lo); int t=upper_bound(ini.begin(),ini.end(),c)-ini.begin()-1; if(t<0||c-fol[t].c>=(1ull<<(2*fol[t].s))) return -1; return t; };
  vector<vector<u32>> gh(nT); { size_t tot=0; vector<int> ts; for(size_t e=0;e<m;e++){ ts.clear(); int t0=tn[g.ea[e]]; auto add=[&](int t){ if(t>=0&&t!=t0&&find(ts.begin(),ts.end(),t)==ts.end()) ts.push_back(t); }; add(tn[g.eb[e]]); i32 la=g.nla[g.ea[e]], lo=g.nlo[g.ea[e]]; int tp=t0; for(u32 k=0;k<=g.pc[e];k++){ i32 a,b; if(k<g.pc[e]){ a=g.P[(g.ps[e]+k)*2]; b=g.P[(g.ps[e]+k)*2+1]; } else { a=g.nla[g.eb[e]]; b=g.nlo[g.eb[e]]; } int tq=bloco(a,b); if(tq!=tp||tq<0){ int s=max(1,(int)(max(abs((i64)a-la),abs((i64)b-lo))/20000)); for(int i=0;i<=s;i++) add(bloco(la+(i64)(a-la)*i/s,lo+(i64)(b-lo)*i/s)); } la=a; lo=b; tp=tq; } for(int t:ts) gh[t].push_back(e); tot+=ts.size(); } DIZ("copias em blocos vizinhos %zu",tot); }
  // listas por bloco
  vector<vector<pair<u32,u32>>> pl(nT), fx(nT); for(size_t i=0;i<g.da.size();i++) pl[tn[g.ea[g.da[i]>>1]]].push_back({g.da[i],g.dt[i]}); for(size_t i=0;i<fxA.size();i++) fx[tn[g.ea[fxA[i]>>1]]].push_back({fxA[i],fxT[i]});
  vector<vector<array<u32,3>>> pr(nT); for(size_t i=0;i<g.pa.size();i++) pr[tn[g.fim(g.pa[i])]].push_back({g.pa[i],UINT_MAX,g.pb[i]}); for(size_t i=0;i<g.qa.size();i++) pr[tn[g.fim(g.qv[i])]].push_back({g.qa[i],g.qv[i],g.qb[i]});
  // ---- grava blocos ----
  FILE*f=fopen(SAI.c_str(),"wb"); vector<u8> cab(128,0); fwrite(cab.data(),1,128,f); u64 pos=128; vector<u32> bp(nT+1,0), lA(nT), rA(nT), rB(nT); vector<u8> r0t(nT); u64 blocos=pos; size_t somaS[24]={0}, maxRaw=0;
  for(size_t t=0;t<nT;t++){ bp[t]=pos-blocos; { double c=0.05; i64 s=1ll<<fol[t].s; /* centro */ u64 cc=fol[t].c; auto jun=[&](u64 v){ v&=0x5555555555555555ull; v=(v|(v>>1))&0x3333333333333333ull; v=(v|(v>>2))&0x0F0F0F0F0F0F0F0Full; v=(v|(v>>4))&0x00FF00FF00FF00FFull; v=(v|(v>>8))&0x0000FFFF0000FFFFull; v=(v|(v>>16))&0xFFFFFFFFull; return (i64)v; }; double lo=(jun(cc)+s/2)*1e-7-180, la=(jun(cc>>1)+s/2)*1e-7-90; int x=min(939,max(0,(int)((lo+75)/c))), y=min(819,max(0,(int)((la+35)/c))); float r=30; for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++){ int X=x+i,Y=y+j; if(X>=0&&Y>=0&&X<940&&Y<820) r=min(r,r0[Y*940+X]); } r0t[t]=(u8)ceil(r); 
      i32 ox=(i32)(jun(cc)/50), oy=(i32)(jun(cc>>1)/50);
      for(int L=0;L<2;L++){ Buf S[20]; u32 n0=fN[t]+(L?nA[t]:0), n1=L?fN[t+1]:fN[t]+nA[t], e0=fE[t]+(L?eA[t]:0), e1=L?fE[t+1]:fE[t]+eA[t]; vector<u32> gg; for(u32 e:gh[t]) if((niv[e]>=1)==(L==0)) gg.push_back(e);
        unordered_map<u32,u32> nm; vector<u32> nl; auto nid=[&](u32 x)->u32{ if(!x) return 0; auto it=nm.find(x); if(it!=nm.end()) return it->second; nl.push_back(x); u32 k=nl.size(); nm[x]=k; return k; };
        i32 px=ox,py=oy; for(u32 v=n0;v<n1;v++){ i32 x=qx(g.nlo[v]), y=qy(g.nla[v]); S[1].z(x-px); S[1].z(y-py); px=x; py=y; S[2].b(info[v]); if(g.nref[v]){ S[11].v(v-n0); S[11].v(nid(g.nref[v])); } }
        u32 pa=n0; auto dentro=[&](u32 v){ return v>=fN[t]&&v<fN[t+1]; };
        auto aresta=[&](u32 e,bool copia){ u32 a=g.ea[e], b=g.eb[e]; if(copia){ S[3].z((i64)a-fN[t]); u32 to=tn[a]; S[14].z((i64)to-(i64)t); S[14].v(e-fE[to]); } else { S[3].v(a-pa); pa=a; } S[4].z((i64)b-(i64)a); u16 q=g.ef[e]; S[5].b(g.ec[e]|(g.ow[e]?16:0)|(niv[e]==2?32:0)|((q&F_ROT)?64:0)|((q&F_TERRA)?128:0)); u32 mx=g.em[e]; S[6].b(((q&F_LINK)?1:0)|((q&F_PRIV)?2:0)|((q&F_PEDAGIO)?4:0)|((q&F_PORTEIRA)?8:0)|((q&F_PEQ)?16:0)|((q&F_URB)?32:0)|(mx?64:0)); S[7].b(g.spd[e]); if(mx) S[8].b(mx); S[9].v(nid(g.en[e])); S[10].v(g.pc[e]);
          i32 ax=qx(g.nlo[a]), ay=qy(g.nla[a]); if(!dentro(a)){ S[13].z(ax-ox); S[13].z(ay-oy); } if(!dentro(b)){ S[13].z(qx(g.nlo[b])-ox); S[13].z(qy(g.nla[b])-oy); } i32 cx=ax,cy=ay; for(u32 k=0;k<g.pc[e];k++){ i32 x=qx(g.P[(g.ps[e]+k)*2+1]), y=qy(g.P[(g.ps[e]+k)*2]); S[12].z(x-cx); S[12].z(y-cy); cx=x; cy=y; } };
        for(u32 e=e0;e<e1;e++) aresta(e,false); for(u32 e:gg) aresta(e,true);
        u32 np=0; for(auto&p:pl[t]){ u32 e=p.first>>1; if(e<e0||e>=e1) continue; np++; S[15].v(p.first-e0*2); S[15].v(nid(p.second)); }
        u32 nf=0; for(auto&p:fx[t]){ u32 e=p.first>>1; if(e<e0||e>=e1) continue; nf++; S[17].v(p.first-e0*2); S[17].v(nid(p.second)); }
        u32 nr=0; for(auto&p:pr[t]){ bool a=niv[p[0]>>1]>=1&&niv[p[2]>>1]>=1&&(p[1]==UINT_MAX||niv[p[1]>>1]>=1); if(a!=(L==0)) continue; nr++; S[16].v(p[1]==UINT_MAX?0:1); S[16].z((i64)p[0]-(i64)fE[t]*2); if(p[1]!=UINT_MAX) S[16].z((i64)p[1]-(i64)fE[t]*2); S[16].z((i64)p[2]-(i64)fE[t]*2); }
        for(u32 x:nl){ string s=txt(x); S[18].v(s.size()); S[18].d.insert(S[18].d.end(),s.begin(),s.end()); }
        u32 nx=0; for(u32 v=n0;v<n1;v++) if(g.nref[v]) nx++;
        Buf H; H.v(n1-n0); H.v(e1-e0); H.v(gg.size()); H.v(nl.size()); H.v(nx); H.v(np); H.v(nr); H.v(nf); for(int i=1;i<=18;i++){ H.v(S[i].d.size()); somaS[i]+=S[i].d.size(); } vector<u8> raw(H.d); for(int i=1;i<=18;i++) raw.insert(raw.end(),S[i].d.begin(),S[i].d.end()); auto z=comprime(raw); fwrite(z.data(),1,z.size(),f); pos+=z.size(); if(L==0){ lA[t]=z.size(); rA[t]=raw.size(); } else rB[t]=raw.size(); maxRaw=max(maxRaw,raw.size()); } } }
  bp[nT]=pos-blocos; DIZ("blocos gravados %.1f MB (maior %zu)",(pos-blocos)/1e6,maxRaw); fprintf(stderr,"  bruto por parte (MB):"); for(int i=1;i<=18;i++) fprintf(stderr," %d:%.1f",i,somaS[i]/1e6); fprintf(stderr,"\n");
  // ---- malha de longa distância ----
  vector<u8> d2(n,0); vector<u8> ov(n,0); auto g2=[&](u32 e){ return niv[e]==2; }; for(size_t e=0;e<m;e++) if(g2(e)){ if(d2[g.ea[e]]<200) d2[g.ea[e]]++; if(d2[g.eb[e]]<200) d2[g.eb[e]]++; }
  for(size_t v=0;v<n;v++) if(d2[v]&&d2[v]!=2) ov[v]=1; for(size_t i=0;i<g.pa.size();i++) if(g2(g.pa[i]>>1)&&g2(g.pb[i]>>1)) ov[g.fim(g.pa[i])]=1; for(size_t i=0;i<g.qa.size();i++) if(g2(g.qv[i]>>1)){ ov[g.ini(g.qv[i])]=1; ov[g.fim(g.qv[i])]=1; }
  auto outro=[&](u32 v,u32 e)->i64{ for(u32 i=g.off[v];i<g.off[v+1];i++){ u32 b=g.adj[i]; if((b>>1)!=e&&g2(b>>1)) return b; } return -1; };
  vector<u8> vis(m,0); auto anda=[&](u32 v0){ for(u32 i=g.off[v0];i<g.off[v0+1];i++){ u32 a=g.adj[i]; if(!g2(a>>1)||vis[a>>1]) continue; double L=0; while(true){ vis[a>>1]=1; L+=g.el[a>>1]/10.0; u32 v=g.fim(a); if(ov[v]) break; if(L>30000){ ov[v]=1; L=0; } i64 b=outro(v,a>>1); if(b<0){ ov[v]=1; break; } if(vis[b>>1]){ ov[v]=1; break; } a=b; } } };
  for(size_t v=0;v<n;v++) if(ov[v]) anda(v); for(size_t e=0;e<m;e++) if(g2(e)&&!vis[e]){ ov[g.ea[e]]=1; anda(g.ea[e]); }
  vector<u32> on; vector<u32> oi(n,UINT_MAX); for(size_t v=0;v<n;v++) if(ov[v]){ oi[v]=on.size(); on.push_back(v); }
  struct Arc{ u32 to,t,l,p,u,d,x; }; vector<Arc> oa; vector<u32> oo(on.size()+1,0); size_t mortos=0;
  auto desc=[&](u32 a,bool saida)->u32{ u32 e=a>>1; u16 q=g.ef[e]; return (saida?g.sai(a):g.chega(a))|((u32)g.ec[e]<<8)|((q&F_LINK)?4096:0)|((q&F_ROT)?8192:0)|((q&F_PRIV)?16384:0)|(g.ow[e]?32768:0); };
  for(size_t i=0;i<on.size();i++){ u32 v0=on[i]; for(u32 q=g.off[v0];q<g.off[v0+1];q++){ u32 a=g.adj[q]; if(!g2(a>>1)||!g.pode(a)) continue; Arc A; A.p=a; A.t=0; double L=0,U=0; u32 ped=0; bool ok=true; u32 c=a; A.t=g.tds[a>>1]; while(true){ u32 e=c>>1; L+=g.el[e]/10.0; if(g.ef[e]&F_TERRA) U+=g.el[e]/10.0; if(g.ef[e]&F_PEDAGIO) ped++; u32 v=g.fim(c); if(ov[v]) break; i64 b=outro(v,e); if(b<0||!g.pode(b)){ ok=false; break; } A.t+=g.vira(c,b,v)+g.tds[b>>1]; c=b; } if(!ok){ mortos++; continue; } A.to=oi[g.fim(c)]; A.u=c; A.l=lround(L); A.d=desc(a,true)|(desc(c,false)<<16); A.x=min(0xFFFFFFu,(u32)lround(U))|(min(255u,ped)<<24); oa.push_back(A); } oo[i+1]=oa.size(); }
  DIZ("malha longa: nos %zu arcos %zu (sem saida %zu)",on.size(),oa.size(),mortos);
  // proibições da malha
  vector<u32> op; for(size_t i=0;i<g.pa.size();i++) if(g2(g.pa[i]>>1)&&g2(g.pb[i]>>1)){ op.push_back(g.pa[i]); op.push_back(g.pb[i]); } vector<u32> oq; for(size_t i=0;i<g.qa.size();i++) if(g2(g.qa[i]>>1)&&g2(g.qv[i]>>1)&&g2(g.qb[i]>>1)){ oq.push_back(g.qa[i]); oq.push_back(g.qv[i]); oq.push_back(g.qb[i]); }
  while(pos%8){ fputc(0,f); pos++; } u64 pT=pos; auto W=[&](const void*p,size_t s){ fwrite(p,1,s,f); pos+=s; }; W(ini.data(),8*nT); W(fN.data(),4*(nT+1)); W(fE.data(),4*(nT+1)); W(bp.data(),4*(nT+1)); W(lA.data(),4*nT); W(rA.data(),4*nT); W(rB.data(),4*nT); { vector<u32> a(nT); for(size_t t=0;t<nT;t++) a[t]=(u32)fol[t].s|((u32)r0t[t]<<8); W(a.data(),4*nT); } W(nA.data(),4*nT); W(eA.data(),4*nT);
  while(pos%8){ fputc(0,f); pos++; } u64 pO=pos; W(on.data(),4*on.size()); { vector<i32> a(on.size()),b(on.size()); vector<u32> c(on.size()); for(size_t i=0;i<on.size();i++){ a[i]=qx(g.nlo[on[i]]); b[i]=qy(g.nla[on[i]]); c[i]=info[on[i]]; } W(a.data(),4*a.size()); W(b.data(),4*b.size()); W(c.data(),4*c.size()); } W(oo.data(),4*oo.size());
  { size_t k=oa.size(); vector<u32> a(k); auto col=[&](auto fn){ for(size_t i=0;i<k;i++) a[i]=fn(oa[i]); W(a.data(),4*k); }; col([](Arc&x){return x.to;}); col([](Arc&x){return x.t;}); col([](Arc&x){return x.l;}); col([](Arc&x){return x.p;}); col([](Arc&x){return x.u;}); col([](Arc&x){return x.d;}); col([](Arc&x){return x.x;}); }
  W(op.data(),4*op.size()); W(oq.data(),4*oq.size());
  { u8*c=cab.data(); memcpy(c,"WRT2",4); auto p4=[&](int o,u32 x){ memcpy(c+o,&x,4); }; auto p8=[&](int o,u64 x){ memcpy(c+o,&x,8); }; p4(4,1); p4(12,nT); p4(16,n); p4(20,m); p4(24,on.size()); p4(28,oa.size()); p8(32,pT); p8(40,pO); p8(48,blocos); p8(56,pos); strncpy((char*)c+64,nomeReg.c_str(),31); p4(96,data); p4(100,op.size()/2); p4(104,oq.size()/3); p4(108,fxA.size()); fseek(f,0,SEEK_SET); fwrite(c,1,128,f); }
  fclose(f); DIZ("total %.1f MB (malha longa %.1f MB)",pos/1e6,(pos-pO)/1e6);
}
