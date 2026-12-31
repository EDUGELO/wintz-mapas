// limpa o grafo: junta trechos iguais, acha rotatórias, mede área urbana, define velocidade, acha ilhas
#include "comum.h"
const string G="g/", H="h/";
int main(){
  auto nla=le<i32>(G+"n_la.bin"), nlo=le<i32>(G+"n_lo.bin"); auto nfl=le<u8>(G+"n_fl.bin"); auto nref=le<u32>(G+"n_ref.bin");
  auto ea=le<u32>(G+"e_a.bin"), eb=le<u32>(G+"e_b.bin"), en=le<u32>(G+"e_n.bin"), el=le<u32>(G+"e_len.bin"); auto ps=le<u64>(G+"e_ps.bin"); auto pc=le<u16>(G+"e_pc.bin"); auto ec=le<u8>(G+"e_c.bin"), em=le<u8>(G+"e_max.bin"), ow=le<u8>(G+"e_ow.bin"); auto ef=le<u16>(G+"e_f.bin");
  auto P=le<i32>(G+"pts.bin");
  auto pa=le<u32>(G+"pro_a.bin"), pb=le<u32>(G+"pro_b.bin"), qa=le<u32>(G+"pr2_a.bin"), qv=le<u32>(G+"pr2_v.bin"), qb=le<u32>(G+"pr2_b.bin"), da=le<u32>(G+"des_a.bin"), dt=le<u32>(G+"des_t.bin");
  size_t nN=nla.size(), nE=ea.size(); DIZ("nos %zu arestas %zu",nN,nE);
  vector<u32> off(nN+1,0), adj(2*nE); auto csr=[&](){ fill(off.begin(),off.end(),0); for(size_t e=0;e<ea.size();e++) if(ea[e]!=UINT_MAX){ off[ea[e]+1]++; off[eb[e]+1]++; } for(size_t i=0;i<nN;i++) off[i+1]+=off[i]; vector<u32> p(off.begin(),off.end()-1); for(size_t e=0;e<ea.size();e++) if(ea[e]!=UINT_MAX){ adj[p[ea[e]]++]=e*2; adj[p[eb[e]]++]=e*2+1; } };
  csr();
  // nós presos (proibição, placa de saída, semáforo)
  vector<u8> preso(nN,0); auto fim=[&](u32 a){ return a&1?ea[a>>1]:eb[a>>1]; }; auto ini=[&](u32 a){ return a&1?eb[a>>1]:ea[a>>1]; };
  for(u32 a:pa) preso[fim(a)]=1; for(u32 a:qv){ preso[ini(a)]=1; preso[fim(a)]=1; } for(size_t i=0;i<nN;i++) if(nref[i]||nfl[i]) preso[i]=1;
  // textos de placa por arco
  unordered_map<u32,u32> placa; for(size_t i=0;i<da.size();i++) placa[da[i]]=dt[i];
  const u16 IGN=F_PONTE|F_TUNEL|F_PISO_CONHECIDO|F_PEDAGIO|F_PORTEIRA;
  // junta cadeias de grau 2 com tudo igual
  vector<i32> P2; P2.reserve(P.size()+4000000); vector<u64> ps2(nE); vector<u32> pc2(nE,0); vector<u8> visto(nE,0), novo_ow(nE,0); vector<u32> na(nE,UINT_MAX), nb(nE,UINT_MAX), nl(nE,0); vector<u16> nf(nE,0); size_t nM=0, juntou=0;
  vector<u32> dono(nE*2,UINT_MAX); // arco antigo -> arco novo (só o primeiro e o último da cadeia interessam)
  vector<u32> srcE; srcE.reserve(nE);
  auto grau=[&](u32 v){ return off[v+1]-off[v]; };
  auto igual=[&](u32 A,u32 B){ // A chega no nó, B sai (arcos)
    u32 e=A>>1,f=B>>1; if(e==f) return false; if(ec[e]!=ec[f]||en[e]!=en[f]||em[e]!=em[f]) return false; if((ef[e]&~IGN)!=(ef[f]&~IGN)) return false; if(((ef[e]^ef[f])&F_PEDAGIO)) return false;
    // mão: sentido relativo ao percurso
    auto rel=[&](u32 X){ u8 o=ow[X>>1]; if(!o) return 0; return (X&1)?3-o:(int)o; }; if(rel(A)!=rel(B)) return false;
    auto t1=placa.find(A), t2=placa.find(B); u32 x=t1==placa.end()?0:t1->second, y=t2==placa.end()?0:t2->second; if(x!=y) return false; t1=placa.find(A^1); t2=placa.find(B^1); x=t1==placa.end()?0:t1->second; y=t2==placa.end()?0:t2->second; return x==y; };
  auto segue=[&](u32 A)->i64{ u32 v=fim(A); if(preso[v]||grau(v)!=2) return -1; u32 x=adj[off[v]], y=adj[off[v]+1]; if((x>>1)==(y>>1)) return -1; u32 B; if((x>>1)==(A>>1)) B=y; else B=x; if(ini(B)!=v) return -1; return igual(A,B)?(i64)B:-1; };
  vector<u32> cad; auto ponto=[&](i32 a,i32 b){ P2.push_back(a); P2.push_back(b); };
  for(u32 e=0;e<nE;e++){ if(visto[e]) continue; // volta até o começo da cadeia
    u32 A=e*2; u32 c=A^1; size_t g=0; while(true){ i64 z=segue(c); if(z<0||(u32)(z>>1)==e||g++>500) break; c=z; } u32 st=c^1; cad.clear(); cad.push_back(st); while(true){ i64 z=segue(cad.back()); if(z<0) break; bool rep=false; for(u32 q:cad) if((q>>1)==(u32)(z>>1)) rep=true; if(rep||cad.size()>500) break; if(visto[z>>1]) break; cad.push_back(z); }
    // laço: não deixa começo==fim
    while(cad.size()>1&&ini(cad[0])==fim(cad.back())) cad.pop_back();
    bool ja=false,tem=false; for(u32 q:cad){ if(visto[q>>1]) ja=true; if((q>>1)==e) tem=true; } if(ja||!tem){ cad.assign(1,e*2); }
    u32 id=nM++; srcE.push_back(cad[0]>>1); ps2[id]=P2.size()/2; u64 len=0; u16 f=0; u32 cnt=0;
    // a cadeia pode começar andando ao contrário da aresta: normaliza para que mão única fique no sentido A->B quando possível
    for(size_t i=0;i<cad.size();i++){ u32 q=cad[i], x=q>>1; visto[x]=1; len+=el[x]; f|=ef[x]; if(i){ u32 v=ini(q); ponto(nla[v],nlo[v]); cnt++; } if(q&1){ for(int k=(int)pc[x]-1;k>=0;k--){ ponto(P[(ps[x]+k)*2],P[(ps[x]+k)*2+1]); cnt++; } } else for(int k=0;k<pc[x];k++){ ponto(P[(ps[x]+k)*2],P[(ps[x]+k)*2+1]); cnt++; } }
    na[id]=ini(cad[0]); nb[id]=fim(cad.back()); nl[id]=len; nf[id]=f; pc2[id]=cnt; u8 o=ow[cad[0]>>1]; if(o&&(cad[0]&1)) o=3-o; novo_ow[id]=o; juntou+=cad.size()-1;
    // arcos: percurso A->B é o arco id*2
    for(u32 q:cad){ dono[q]=id*2; dono[q^1]=id*2+1; }
  }
  DIZ("juntou %zu trechos -> %zu arestas",juntou,nM);
  { auto pick8=[&](vector<u8>&v){ vector<u8> r(nM); for(size_t i=0;i<nM;i++) r[i]=v[srcE[i]]; v.swap(r); }; pick8(ec); pick8(em); vector<u32> r(nM); for(size_t i=0;i<nM;i++) r[i]=en[srcE[i]]; en.swap(r); }
  auto troca=[&](vector<u32>&v){ for(auto&x:v) x=dono[x]; }; troca(pa); troca(pb); troca(qa); troca(qv); troca(qb); { map<u32,u32> d; for(size_t i=0;i<da.size();i++) d[dono[da[i]]]=dt[i]; da.clear(); dt.clear(); for(auto&x:d){ da.push_back(x.first); dt.push_back(x.second);} }
  na.resize(nM); nb.resize(nM); nl.resize(nM); nf.resize(nM); pc2.resize(nM); ps2.resize(nM); novo_ow.resize(nM); ea.swap(na); eb.swap(nb); el.swap(nl); ef.swap(nf); ps.swap(ps2); P.swap(P2); ow.swap(novo_ow); vector<u32> pcn(pc2); nE=nM;
  vector<i32>().swap(P2); vector<u32>().swap(dono); adj.resize(2*nE); csr();
  // ---- rotatórias ----
  { size_t nR=0; vector<u32> o1(nN+1,0),a1; vector<u8> cand(nE,0); for(u32 e=0;e<nE;e++) if(ow[e]&&el[e]<2500&&ec[e]!=11) cand[e]=1; for(u32 e=0;e<nE;e++) if(cand[e]) o1[(ow[e]==1?ea[e]:eb[e])+1]++; for(size_t i=0;i<nN;i++) o1[i+1]+=o1[i]; a1.resize(o1[nN]); { vector<u32> p(o1.begin(),o1.end()-1); for(u32 e=0;e<nE;e++) if(cand[e]) a1[p[ow[e]==1?ea[e]:eb[e]]++]=e; }
    vector<pair<double,double>> D,xy; struct It{ u32 v; vector<u32> c; double l; };
    for(u32 e=0;e<nE;e++){ if(!cand[e]||(ef[e]&F_ROT)) continue; u32 s=ow[e]==1?ea[e]:eb[e], t=ow[e]==1?eb[e]:ea[e]; vector<It> st; st.push_back({t,{e},el[e]/10.0}); vector<u32> ach; int it=0;
      while(!st.empty()&&ach.empty()&&it<400){ it++; It x=move(st.back()); st.pop_back(); if(x.c.size()>12) continue; for(u32 q=o1[x.v];q<o1[x.v+1];q++){ u32 f=a1[q]; if(find(x.c.begin(),x.c.end(),f)!=x.c.end()) continue; double l=x.l+el[f]/10.0; if(l>450) continue; u32 w=ow[f]==1?eb[f]:ea[f]; if(w==s){ ach=x.c; ach.push_back(f); break; } It y; y.v=w; y.c=x.c; y.c.push_back(f); y.l=l; st.push_back(move(y)); } }
      if(ach.empty()) continue; xy.clear(); double la0=nla[s]*1e-7, kx=mxlat(la0); auto add=[&](i32 a,i32 b){ xy.push_back({b*1e-7*kx,a*1e-7*110574}); };
      for(u32 f:ach){ bool fw=ow[f]==1; u32 v=fw?ea[f]:eb[f]; add(nla[v],nlo[v]); for(u32 k=0;k<pcn[f];k++){ u64 j=ps[f]+(fw?k:pcn[f]-1-k); add(P[j*2],P[j*2+1]); } }
      if(xy.size()<3) continue; D.clear(); double per=0; for(size_t k=0;k<xy.size();k++){ auto a=xy[k],b=xy[(k+1)%xy.size()]; double d=hypot(b.first-a.first,b.second-a.second); per+=d; int n=max(1,(int)(d/2)); for(int j=0;j<n;j++) D.push_back({a.first+(b.first-a.first)*j/n,a.second+(b.second-a.second)*j/n}); }
      if(per<12||per>450) continue; double cx=0,cy=0; for(auto&p:D){cx+=p.first;cy+=p.second;} cx/=D.size(); cy/=D.size(); double m=0; vector<double> r; for(auto&p:D){ double d=hypot(p.first-cx,p.second-cy); r.push_back(d); m+=d; } m/=r.size(); double v=0; for(double x:r) v+=(x-m)*(x-m); double cv=sqrt(v/r.size())/m; if(cv<0.085){ for(u32 f:ach){ if(!(ef[f]&F_ROT)) nR++; ef[f]|=F_ROT; } } }
    DIZ("arestas de rotatoria %zu",nR); }
  // ---- densidade urbana ----
  { unordered_map<u64,u32> cel; cel.reserve(2000000); auto ch=[&](i32 a,i32 b){ return ((u64)(u32)((a+900000000)/100000)<<32)|(u32)((b+1800000000)/100000); };
    for(u32 e=0;e<nE;e++) if(ec[e]>=3&&ec[e]<=7&&el[e]<4000&&!(ef[e]&F_TERRA&&ec[e]==7)) cel[ch(nla[ea[e]],nlo[ea[e]])]++;
    size_t nu=0; for(u32 e=0;e<nE;e++){ u32 v=ea[e], w=eb[e]; i32 a=(i32)(((i64)nla[v]+nla[w])/2), b=(i32)(((i64)nlo[v]+nlo[w])/2); u32 s=0; for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++){ auto it=cel.find(ch(a+i*100000,b+j*100000)); if(it!=cel.end()) s+=it->second; } if(s>=360){ ef[e]|=F_URB; nu++; } } DIZ("urbanas %zu",nu); }
  // ---- velocidade usada no tempo ----
  vector<u8> spd(nE); for(u32 e=0;e<nE;e++){ int c=ec[e], m=em[e]; bool t=ef[e]&F_TERRA, u=ef[e]&F_URB, lk=ef[e]&F_LINK, k=ef[e]&F_PISO_CONHECIDO; double v;
    switch(c){ case 0: v=m?m*(u?0.82:0.89):(u?80:98); break; case 1: v=m?m*(u?0.77:(m>=100?0.88:0.91)):(u?56:84); break; case 2: v=m?m*(u?0.72:0.89):(u?42:74); break; case 3: v=m?m*(u?0.71:0.86):(u?37:64); break; case 4: v=m?min(m*(u?0.70:0.78),62.0):(u?33:48); break;
      case 5: v=m?min(m*0.72,30.0):26; break; case 6: v=12; break; case 7: v=m?min(m*0.72,50.0):(u?28:38); break; case 8: v=m?min(m*0.6,18.0):14; break; case 9: v=20; break; case 11: v=9; break; default: v=22; }
    if(t){ double lim=c<=2?44:c==3?41:c==4?36:c==7?31:c==9?16:18; v=min(v,lim); } else if(!k&&c==7&&!u) v=min(v,38.0);
    if(lk&&c<=4) v=min(v,m?min(m*0.72,c==0?66.0:c==1?60.0:c==2?52.0:45.0):(c==0?55.0:c==1?48.0:36.0)); if(ef[e]&F_ROT) v=min(v,30.0); if(ef[e]&F_PRIV) v=min(v,20.0); spd[e]=(u8)max(5.0,round(v)); }
  // ---- ilhas: componentes fortes pequenos ----
  { // Tarjan sem recursão
    vector<u32> num(nN,0), low(nN,0), comp(nN,UINT_MAX), pil, it(nN); vector<u32> tam; u32 cnt=0; vector<u32> pc3; vector<u32> st;
    for(u32 s=0;s<nN;s++){ if(num[s]||off[s]==off[s+1]) continue; st.push_back(s); num[s]=low[s]=++cnt; it[s]=off[s]; pil.push_back(s); while(!st.empty()){ u32 v=st.back(); if(it[v]<off[v+1]){ u32 A=adj[it[v]++]; u32 e=A>>1; if((A&1)?ow[e]==1:ow[e]==2) continue; u32 w=(A&1)?ea[e]:eb[e]; if(!num[w]){ num[w]=low[w]=++cnt; it[w]=off[w]; pil.push_back(w); st.push_back(w); } else if(comp[w]==UINT_MAX) low[v]=min(low[v],num[w]); } else { st.pop_back(); if(!st.empty()) low[st.back()]=min(low[st.back()],low[v]); if(low[v]==num[v]){ u32 k=0; while(true){ u32 w=pil.back(); pil.pop_back(); comp[w]=tam.size(); k++; if(w==v) break; } tam.push_back(k); } } } }
    vector<u32> t2(tam); sort(t2.rbegin(),t2.rend()); fprintf(stderr,"componentes %zu maiores:",tam.size()); for(size_t i=0;i<min<size_t>(14,t2.size());i++) fprintf(stderr," %u",t2[i]); fprintf(stderr,"\n"); size_t p=0; for(u32 e=0;e<nE;e++){ if(comp[ea[e]]!=comp[eb[e]]||tam[comp[ea[e]]]<1500){ ef[e]|=F_PEQ; p++; } } DIZ("arestas em ilhas pequenas ou becos de mao unica %zu",p); }
  // contagem
  { size_t c[12]={0}; double km[12]={0}; for(u32 e=0;e<nE;e++){ c[ec[e]]++; km[ec[e]]+=el[e]/1e4; } const char*nm[12]={"motorway","trunk","primary","secondary","tertiary","residential","living","unclassified","service","track","unknown","balsa"}; for(int i=0;i<12;i++) fprintf(stderr,"  %-13s %9zu  %10.0f km\n",nm[i],c[i],km[i]); }
  // nós usados
  { vector<u32> nov(nN,UINT_MAX); size_t k=0; for(size_t i=0;i<nN;i++) if(off[i+1]>off[i]) nov[i]=k++; vector<i32> a(k),b(k); vector<u8> f(k); vector<u32> r(k); for(size_t i=0;i<nN;i++) if(nov[i]!=UINT_MAX){ a[nov[i]]=nla[i]; b[nov[i]]=nlo[i]; f[nov[i]]=nfl[i]; r[nov[i]]=nref[i]; } for(auto&x:ea) x=nov[x]; for(auto&x:eb) x=nov[x]; nla.swap(a); nlo.swap(b); nfl.swap(f); nref.swap(r); DIZ("nos usados %zu",k); }
  grava(H+"n_la.bin",nla); grava(H+"n_lo.bin",nlo); grava(H+"n_fl.bin",nfl); grava(H+"n_ref.bin",nref); grava(H+"e_a.bin",ea); grava(H+"e_b.bin",eb); grava(H+"e_n.bin",en); grava(H+"e_len.bin",el); grava(H+"e_ps.bin",ps); grava(H+"e_pc.bin",pcn); grava(H+"e_c.bin",ec); grava(H+"e_max.bin",em); grava(H+"e_ow.bin",ow); grava(H+"e_f.bin",ef); grava(H+"e_spd.bin",spd); grava(H+"pts.bin",P);
  grava(H+"pro_a.bin",pa); grava(H+"pro_b.bin",pb); grava(H+"pr2_a.bin",qa); grava(H+"pr2_v.bin",qv); grava(H+"pr2_b.bin",qb); grava(H+"des_a.bin",da); grava(H+"des_t.bin",dt); DIZ("fim: %zu pontos",P.size()/2);
}
