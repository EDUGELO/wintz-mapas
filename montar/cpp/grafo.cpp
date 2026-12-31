// Overture achatado -> grafo (nós, arestas, proibições, placas)
#include "comum.h"
const string D="flat/", G="g/";
struct Faixa { size_t i=0; }; // ponteiro andante por rid
int main(int argc,char**argv){
  double TOL0=argc>1?atof(argv[1]):3.0, TOL1=argc>2?atof(argv[2]):2.0;
  Map<u64> segid(D+"seg_id.bin"); Map<u8> scls(D+"seg_cls.bin"), ssub(D+"seg_sub.bin"); Map<u32> snome(D+"seg_nome.bin"), snpt(D+"seg_npt.bin"); Map<i32> pt(D+"pt.bin");
  Map<u32> cr(D+"con_rid.bin"); Map<u64> cid(D+"con_id.bin"); Map<double> cat(D+"con_at.bin");
  Map<u32> nr(D+"nome_rid.bin"), ni(D+"nome_id.bin"); Map<float> nb0(D+"nome_b0.bin"), nb1(D+"nome_b1.bin");
  Map<u32> vr(D+"vel_rid.bin"); Map<u8> vv(D+"vel_v.bin"), vh(D+"vel_h.bin"); Map<float> vb0(D+"vel_b0.bin"), vb1(D+"vel_b1.bin");
  Map<u32> ar(D+"ace_rid.bin"); Map<u8> at(D+"ace_t.bin"), ah(D+"ace_h.bin"), au(D+"ace_u.bin"); Map<float> ab0(D+"ace_b0.bin"), ab1(D+"ace_b1.bin");
  Map<u32> pr(D+"pis_rid.bin"); Map<u8> pv(D+"pis_v.bin"); Map<float> pb0(D+"pis_b0.bin"), pb1(D+"pis_b1.bin");
  Map<u32> mr(D+"mar_rid.bin"); Map<u8> mv(D+"mar_v.bin"); Map<float> mb0(D+"mar_b0.bin"), mb1(D+"mar_b1.bin");
  Map<u32> rr(D+"rod_rid.bin"), ri(D+"rod_id.bin"); Map<u8> re(D+"rod_e.bin"); Map<float> rb0(D+"rod_b0.bin"), rb1(D+"rod_b1.bin");
  Map<u32> toff(D+"txt_off.bin"); Map<char> tdat(D+"txt.bin");
  // pontos (semáforo etc.) por coordenada exata: chave -> tipo, texto
  Map<i32> px(D+"pto_x.bin",true), py(D+"pto_y.bin",true); Map<u8> ptp(D+"pto_t.bin",true); Map<u32> ptx(D+"pto_txt.bin",true);
  size_t nS=segid.n; DIZ("segmentos %zu, pontos %zu, conectores %zu",nS,pt.n/2,cr.n);
  unordered_map<u64,u32> pto; pto.reserve(px.n*2); for(size_t i=0;i<px.n;i++){ u64 k=((u64)(u32)px[i]<<32)|(u32)py[i]; auto it=pto.find(k); if(it==pto.end()||ptp[i]==3) pto[k]=i; }
  DIZ("pontos de apoio %zu",pto.size());
  // filtro rápido (bloom) para não consultar o mapa 110 milhões de vezes
  vector<u64> bloom(1<<20,0); auto hk=[](u64 k){ k*=0x9E3779B97F4A7C15ull; return k^(k>>29);};
  for(auto&x:pto){ u64 h=hk(x.first); bloom[(h>>6)&((1<<20)-1)]|=1ull<<(h&63); }
  vector<string> txt; txt.reserve(toff.n+400000); for(size_t i=0;i+1<toff.n;i++) txt.emplace_back(tdat.p+toff[i],tdat.p+toff[i+1]);
  // nós: conectores usados 2x ou mais
  vector<u64> ids(cid.p,cid.p+cid.n); sort(ids.begin(),ids.end());
  vector<u64> comp; comp.reserve(ids.size()/2); { size_t i=0; while(i<ids.size()){ size_t j=i; while(j<ids.size()&&ids[j]==ids[i]) j++; if(j-i>=2) comp.push_back(ids[i]); i=j; } }
  vector<u64>().swap(ids); DIZ("conectores compartilhados %zu",comp.size());
  auto share=[&](u64 id)->i64{ auto it=lower_bound(comp.begin(),comp.end(),id); return it!=comp.end()&&*it==id?(i64)(it-comp.begin()):-1; };
  size_t nC=comp.size();
  vector<i32> nla(nC,INT_MIN), nlo(nC,INT_MIN); vector<u8> nfl(nC,0); // nfl: 1 semáforo
  vector<u32> nref(nC,0);
  vector<u32> ea,eb,en,elen; vector<u64> eps; vector<u16> epc; vector<u8> ec,emax,eow; vector<u16> ef; vector<i32> P; vector<u32> segE(nS+1,0);
  size_t cap=17000000; ea.reserve(cap);eb.reserve(cap);en.reserve(cap);elen.reserve(cap);eps.reserve(cap);epc.reserve(cap);ec.reserve(cap);emax.reserve(cap);eow.reserve(cap);ef.reserve(cap); P.reserve(90000000);
  unordered_map<string,u32> novo; novo.reserve(400000);
  auto rotulo=[&](u32 nm,u32 r1,u32 r2)->u32{ if(!r1) return nm; const string&s=txt[nm]; string a=txt[r1]; if(r2&&r2!=r1) a+=" / "+txt[r2]; if(!s.empty()&&s.find(txt[r1])!=string::npos) return nm; string o=s.empty()?a:s+" · "+a; auto it=novo.find(o); if(it!=novo.end()) return it->second; u32 id=txt.size(); txt.push_back(o); novo[o]=id; return id; };
  vector<double> TX(50000),TY(50000); for(int i=0;i<50000;i++){ double m=((i+0.5)/1000-40)*M_PI/180, e2=0.00669437999014, a=6378137.0, w=1-e2*sin(m)*sin(m); TX[i]=a/sqrt(w)*cos(m)*M_PI/180; TY[i]=a*(1-e2)/pow(w,1.5)*M_PI/180; }
  u64 po=0; size_t ci=0, ini_n=0,ini_v=0,ini_a=0,ini_p=0,ini_m=0,ini_r=0; double errMax=0; size_t errN=0, nLoop=0, nPseudo=0, nDrop=0, nSemNo=0;
  vector<double> cum; vector<pair<int,i64>> cut; vector<char> ke;
  auto anda=[&](Map<u32>&R,size_t&i,u32 s){ while(i<R.n&&R[i]<s) i++; size_t j=i; while(j<R.n&&R[j]==s) j++; return j; };
  vector<double> la,lo;
  for(u32 s=0;s<nS;s++){
    segE[s]=ea.size(); u32 np=snpt[s]; const i32* g=pt.p+po*2; po+=np;
    size_t c0=ci; while(ci<cr.n&&cr[ci]==s) ci++;
    size_t n1=anda(nr,ini_n,s), v1=anda(vr,ini_v,s), a1=anda(ar,ini_a,s), p1=anda(pr,ini_p,s), m1=anda(mr,ini_m,s), r1=anda(rr,ini_r,s);
    if(np<2) continue;
    la.resize(np); lo.resize(np); cum.resize(np); for(u32 i=0;i<np;i++){ lo[i]=g[2*i]*1e-7; la[i]=g[2*i+1]*1e-7; }
    double kx=mxlat(la[np/2]); cum[0]=0; for(u32 i=1;i<np;i++){ double m=(la[i]+la[i-1])/2; int q=(int)((m+40)*1000); if(q<0) q=0; if(q>=50000) q=49999; double dx=(lo[i]-lo[i-1])*TX[q], dy=(la[i]-la[i-1])*TY[q]; cum[i]=cum[i-1]+sqrt(dx*dx+dy*dy);} double L=cum[np-1]; if(L<=0.3) L=max(L,0.3);
    // cortes: índice do vértice + nó
    cut.clear();
    for(size_t c=c0;c<ci;c++){ i64 k=share(cid[c]); double d=cat[c]*L; int v; if(cat[c]<=1e-9) v=0; else if(cat[c]>=1-1e-9) v=np-1; else { v=lower_bound(cum.begin(),cum.end(),d)-cum.begin(); if(v>=(int)np) v=np-1; if(v>0&&fabs(cum[v-1]-d)<fabs(cum[v]-d)) v--; double e=fabs(cum[v]-d); if(k>=0){ if(e>errMax) errMax=e; if(e>2) errN++; } }
      if(k<0&&v!=0&&v!=(int)np-1) continue;
      cut.push_back({v,k}); }
    sort(cut.begin(),cut.end(),[](const pair<int,i64>&a,const pair<int,i64>&b){ return a.first<b.first||(a.first==b.first&&a.second>b.second);});
    // tira repetidos no mesmo vértice
    { size_t w=0; for(size_t i=0;i<cut.size();i++){ if(w&&cut[w-1].first==cut[i].first){ if(cut[w-1].second<0) cut[w-1].second=cut[i].second; continue;} cut[w++]=cut[i]; } cut.resize(w); }
    if(cut.empty()||cut[0].first!=0) cut.insert(cut.begin(),{0,-1}); if(cut.back().first!=(int)np-1) cut.push_back({(int)np-1,-1});
    // mudança de nome/limite/piso no meio de um trecho longo: nó extra num vértice
    auto extra=[&](float b){ if(b<=0.0005f||b>=0.9995f) return; double d=b*L; int v=lower_bound(cum.begin(),cum.end(),d)-cum.begin(); if(v>=(int)np) v=np-1; if(v>0&&fabs(cum[v-1]-d)<fabs(cum[v]-d)) v--; if(fabs(cum[v]-d)>60) return; for(auto&c:cut) if(fabs(cum[c.first]-cum[v])<120) return; auto it=lower_bound(cut.begin(),cut.end(),make_pair(v,(i64)-2)); cut.insert(it,{v,-1}); nPseudo++; };
    if(np>2){ for(size_t i=ini_n;i<n1;i++){ extra(nb0[i]); extra(nb1[i]); } for(size_t i=ini_v;i<v1;i++){ extra(vb0[i]); extra(vb1[i]); } for(size_t i=ini_p;i<p1;i++){ extra(pb0[i]); extra(pb1[i]); } }
    // laço fechado: precisa de um nó no meio
    { size_t q=0; while(q+1<cut.size()){ if(cut[q].second>=0&&cut[q].second==cut[q+1].second){ int m=(cut[q].first+cut[q+1].first)/2; if(m>cut[q].first&&m<cut[q+1].first){ cut.insert(cut.begin()+q+1,{m,-1}); nLoop++; } } q++; } }
    // cria nós que faltam
    for(auto&c:cut){ if(c.second<0){ c.second=nla.size(); nla.push_back(INT_MIN); nlo.push_back(INT_MIN); nfl.push_back(0); nref.push_back(0);} i64 k=c.second; if(nla[k]==INT_MIN){ nlo[k]=g[2*c.first]; nla[k]=g[2*c.first+1]; } }
    u8 cls=scls[s];
    // pontos de apoio em cima do traçado
    static vector<pair<int,u32>> ev; ev.clear(); if(!pto.empty()) for(u32 i=0;i<np;i++){ u64 k=((u64)(u32)g[2*i]<<32)|(u32)g[2*i+1]; u64 h=hk(k); if(!(bloom[(h>>6)&((1<<20)-1)]>>(h&63)&1)) continue; auto it=pto.find(k); if(it!=pto.end()) ev.push_back({(int)i,it->second}); }
    for(auto&e:ev){ u8 t=ptp[e.second]; if(t==1){ // semáforo: nó mais perto
        double b=1e9; i64 bk=-1; for(auto&c:cut){ double d=fabs(cum[c.first]-cum[e.first]); if(d<b){ b=d; bk=c.second; } } if(b<45) nfl[bk]|=1; else nSemNo++; }
      else if(t==3){ for(auto&c:cut) if(c.first==e.first&&ptx[e.second]) nref[c.second]=ptx[e.second]; } }
    for(size_t q=0;q+1<cut.size();q++){
      int va=cut[q].first, vb=cut[q+1].first; if(vb<=va) continue; double da=cum[va], db=cum[vb]; float mid=(float)((da+db)/2/L);
      auto cobre=[&](float b0,float b1){ return mid>=b0-1e-6f&&mid<=b1+1e-6f; };
      u16 fl=0; bool fora=false; for(size_t i=ini_m;i<m1;i++) if(cobre(mb0[i],mb1[i])){ u8 m=mv[i]; if(m&(8|16)) fora=true; if(m&1) fl|=F_PONTE; if(m&2) fl|=F_LINK; if(m&4) fl|=F_TUNEL; }
      if(ssub[s]==0) fl|=F_LINK; if(cls==11) fl|=F_BALSA;
      bool f=true,b=true,pf=false,pb=false; for(size_t i=ini_a;i<a1;i++) if(cobre(ab0[i],ab1[i])){ bool neg=at[i]==1; if(ah[i]!=1){ f=!neg; pf=!neg&&au[i]>0; } if(ah[i]!=0){ b=!neg; pb=!neg&&au[i]>0; } }
      if(fora||(!f&&!b)){ nDrop++; continue; }
      if((f&&pf)||(b&&pb)) fl|=F_PRIV;
      u8 ow=f&&b?0:f?1:2;
      u32 nm=snome[s]; bool achou=false; for(size_t i=ini_n;i<n1;i++) if(cobre(nb0[i],nb1[i])){ nm=ni[i]; achou=true; break; }
      if(!achou&&n1>ini_n) nm=0;   // o segmento tem nomes por trecho e este pedaço não tem nenhum
      u32 r_1=0,r_2=0; bool est=false; for(size_t i=ini_r;i<r1;i++) if(cobre(rb0[i],rb1[i])){ if(!r_1){ r_1=ri[i]; est=re[i]; } else if(est&&!re[i]){ r_2=0; r_1=ri[i]; est=false; } else if(!r_2&&est==(bool)re[i]&&ri[i]!=r_1) r_2=ri[i]; }
      if(cls<=4||cls==7) nm=rotulo(nm,r_1,r_2);
      int mx=0; for(size_t i=ini_v;i<v1;i++) if(vh[i]!=1&&cobre(vb0[i],vb1[i])) mx=vv[i];
      bool terra=false,pis=false; for(size_t i=ini_p;i<p1;i++) if(cobre(pb0[i],pb1[i])){ if(pv[i]>=1){ pis=true; terra=pv[i]==2||pv[i]==3||pv[i]==4; } }
      if(terra) fl|=F_TERRA; if(pis) fl|=F_PISO_CONHECIDO;
      for(auto&e:ev) if(e.first>=va&&e.first<=vb){ u8 t=ptp[e.second]; if(t==2) fl|=F_PEDAGIO; else if(t==4&&(e.first>va||q==0)) fl|=F_PORTEIRA; }
      // simplifica
      int nv=vb-va+1; ke.assign(nv,0); ke[0]=ke[nv-1]=1; double tol=cls<=3?TOL1:TOL0; static vector<pair<int,int>> st; st.clear(); st.push_back({0,nv-1});
      while(!st.empty()){ auto [i,j]=st.back(); st.pop_back(); if(j-i<2) continue; double ax=lo[va+i]*kx, ay=la[va+i]*110574, bx=lo[va+j]*kx, by=la[va+j]*110574, dx=bx-ax, dy=by-ay, LL=sqrt(dx*dx+dy*dy); double md=-1; int mk=-1; for(int k=i+1;k<j;k++){ double X=lo[va+k]*kx-ax, Y=la[va+k]*110574-ay; double d; if(LL<0.5) d=sqrt(X*X+Y*Y); else { double t=(X*dx+Y*dy)/(LL*LL); if(t<0) d=sqrt(X*X+Y*Y); else if(t>1) d=hypot(X-dx,Y-dy); else d=fabs(dy*X-dx*Y)/LL; } if(d>md){ md=d; mk=k; } } if(md>tol){ ke[mk]=1; st.push_back({i,mk}); st.push_back({mk,j}); } }
      u64 ps=P.size()/2; u32 pc=0; for(int k=1;k<nv-1;k++) if(ke[k]){ P.push_back(g[2*(va+k)+1]); P.push_back(g[2*(va+k)]); pc++; }
      if(pc>65000){ fprintf(stderr,"aresta com pontos demais\n"); exit(1);} 
      ea.push_back(cut[q].second); eb.push_back(cut[q+1].second); en.push_back(nm); elen.push_back(max(1u,(u32)lround((db-da)*10))); eps.push_back(ps); epc.push_back(pc); ec.push_back(cls); emax.push_back(min(mx,130)); eow.push_back(ow); ef.push_back(fl);
    }
    ini_n=n1; ini_v=v1; ini_a=a1; ini_p=p1; ini_m=m1; ini_r=r1;
  }
  segE[nS]=ea.size();
  DIZ("nos %zu arestas %zu pontos %zu | erro max conector %.2f m (>2m: %zu) lacos %zu extras %zu descartadas %zu semaforo solto %zu textos %zu",nla.size(),ea.size(),P.size()/2,errMax,errN,nLoop,nPseudo,nDrop,nSemNo,txt.size());
  // segmento por id
  vector<pair<u64,u32>> sid(nS); for(u32 i=0;i<nS;i++) sid[i]={segid[i],i}; sort(sid.begin(),sid.end());
  auto acha=[&](u64 h)->i64{ auto it=lower_bound(sid.begin(),sid.end(),make_pair(h,(u32)0)); return it!=sid.end()&&it->first==h?(i64)it->second:-1; };
  // arco (aresta*2+sentido) do segmento que chega (ou sai) no nó, andando no sentido h
  auto chega=[&](u32 s,int h,u32 no)->i64{ for(u32 e=segE[s];e<segE[s+1];e++){ if(h==0&&eb[e]==no&&eow[e]!=2) return (i64)e*2; if(h==1&&ea[e]==no&&eow[e]!=1) return (i64)e*2+1; } return -1; };
  auto sai=[&](u32 s,int h,u32 no)->i64{ for(u32 e=segE[s];e<segE[s+1];e++){ if(h==0&&ea[e]==no&&eow[e]!=2) return (i64)e*2; if(h==1&&eb[e]==no&&eow[e]!=1) return (i64)e*2+1; } return -1; };
  { Map<u32> r(D+"pro_rid.bin"); Map<u8> h(D+"pro_h.bin"), f(D+"pro_f.bin"); Map<u64> c(D+"pro_c.bin"), t(D+"pro_s.bin"); vector<u32> pa,pb; size_t falha=0;
    for(size_t i=0;i<r.n;i++){ i64 no=share(c[i]); i64 to=acha(t[i]); if(no<0||to<0){ falha++; continue; } bool al=false; for(int x=0;x<2;x++){ if(h[i]!=2&&h[i]!=x) continue; i64 A=chega(r[i],x,no); if(A<0) continue; for(int y=0;y<2;y++){ if(f[i]!=2&&f[i]!=y) continue; i64 B=sai(to,y,no); if(B<0) continue; pa.push_back(A); pb.push_back(B); al=true; } } if(!al) falha++; }
    grava(G+"pro_a.bin",pa); grava(G+"pro_b.bin",pb); DIZ("proibicoes %zu (sem par %zu)",pa.size(),falha); }
  { Map<u32> r(D+"pr2_rid.bin"); Map<u8> h(D+"pr2_h.bin"), f(D+"pr2_f.bin"); Map<u64> c1(D+"pr2_c1.bin"), s1(D+"pr2_s1.bin"), c2(D+"pr2_c2.bin"), s2(D+"pr2_s2.bin"); vector<u32> pa,pv,pb; size_t falha=0;
    for(size_t i=0;i<r.n;i++){ i64 n1=share(c1[i]), n2=share(c2[i]), v=acha(s1[i]), to=acha(s2[i]); if(n1<0||n2<0||v<0||to<0){ falha++; continue; } bool al=false; i64 V=-1; for(u32 e=segE[v];e<segE[v+1];e++){ if(ea[e]==n1&&eb[e]==n2&&eow[e]!=2) V=(i64)e*2; if(eb[e]==n1&&ea[e]==n2&&eow[e]!=1) V=(i64)e*2+1; } if(V<0){ falha++; continue; }
      for(int x=0;x<2;x++){ if(h[i]!=2&&h[i]!=x) continue; i64 A=chega(r[i],x,n1); if(A<0) continue; for(int y=0;y<2;y++){ if(f[i]!=2&&f[i]!=y) continue; i64 B=sai(to,y,n2); if(B<0) continue; pa.push_back(A); pv.push_back(V); pb.push_back(B); al=true; } } if(!al) falha++; }
    grava(G+"pr2_a.bin",pa); grava(G+"pr2_v.bin",pv); grava(G+"pr2_b.bin",pb); DIZ("proibicoes com via %zu (sem par %zu)",pa.size(),falha); }
  { Map<u32> r(D+"des_rid.bin"), t(D+"des_t.bin"); Map<u64> ts(D+"des_s.bin"); Map<u8> fh(D+"des_f.bin"); map<u32,u32> d; size_t falha=0;
    // a placa vale para o segmento de destino inteiro, no sentido indicado
    for(size_t i=0;i<r.n;i++){ i64 to=acha(ts[i]); if(to<0){ falha++; continue; } bool al=false; for(u32 e=segE[to];e<segE[to+1];e++) for(int y=0;y<2;y++){ if(fh[i]!=2&&fh[i]!=y) continue; if((y==0&&eow[e]==2)||(y==1&&eow[e]==1)) continue; u32 B=e*2+y; auto it=d.find(B); if(it==d.end()||txt[it->second].size()<txt[t[i]].size()) d[B]=t[i]; al=true; } if(!al) falha++; }
    vector<u32> a,b; for(auto&x:d){ a.push_back(x.first); b.push_back(x.second);} grava(G+"des_a.bin",a); grava(G+"des_t.bin",b); DIZ("placas %zu (sem par %zu)",a.size(),falha); }
  // balsas: ligam pontos às pontas mais próximas (feito depois)
  grava(G+"n_la.bin",nla); grava(G+"n_lo.bin",nlo); grava(G+"n_fl.bin",nfl); grava(G+"n_ref.bin",nref);
  grava(G+"e_a.bin",ea); grava(G+"e_b.bin",eb); grava(G+"e_n.bin",en); grava(G+"e_len.bin",elen); grava(G+"e_ps.bin",eps); grava(G+"e_pc.bin",epc); grava(G+"e_c.bin",ec); grava(G+"e_max.bin",emax); grava(G+"e_ow.bin",eow); grava(G+"e_f.bin",ef); grava(G+"pts.bin",P);
  { vector<u32> o(txt.size()+1,0); string all; for(size_t i=0;i<txt.size();i++){ all+=txt[i]; o[i+1]=all.size(); } grava(G+"txt_off.bin",o); vector<char> v(all.begin(),all.end()); grava(G+"txt.bin",v); }
  DIZ("gravado");
}
