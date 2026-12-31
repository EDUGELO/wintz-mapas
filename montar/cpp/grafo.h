#pragma once
#include "comum.h"
static inline u64 esp(u32 x){ u64 v=x; v=(v|(v<<16))&0x0000FFFF0000FFFFull; v=(v|(v<<8))&0x00FF00FF00FF00FFull; v=(v|(v<<4))&0x0F0F0F0F0F0F0F0Full; v=(v|(v<<2))&0x3333333333333333ull; v=(v|(v<<1))&0x5555555555555555ull; return v; }
static inline u64 morton(i32 la,i32 lo){ u32 x=(u32)((i64)lo+1800000000ll), y=(u32)((i64)la+900000000ll); return esp(x)|(esp(y)<<1); }
// rumo em 1/256 de volta (0 = norte, horário)
static inline u8 rumo(double dx,double dy){ double a=atan2(dx,dy)*128/M_PI; int i=(int)lround(a); return (u8)(i&255); }
struct Grafo {
  vector<i32> nla,nlo; vector<u8> nfl; vector<u32> nref; vector<u32> ea,eb,en,el,pc; vector<u64> ps; vector<u8> ec,em,ow,spd; vector<u16> ef; vector<i32> P; vector<u32> pa,pb,qa,qv,qb,da,dt;
  vector<u32> off,adj; vector<u8> b0,b1; /* rumo saindo de a; rumo chegando em b */ vector<u8> nd; vector<u32> tds; // tempo em ds
  unordered_set<u64> proib; vector<u8> temP;
  size_t N() const { return nla.size(); } size_t E() const { return ea.size(); }
  void carrega(const string&H){ nla=le<i32>(H+"n_la.bin"); nlo=le<i32>(H+"n_lo.bin"); nfl=le<u8>(H+"n_fl.bin"); nref=le<u32>(H+"n_ref.bin"); ea=le<u32>(H+"e_a.bin"); eb=le<u32>(H+"e_b.bin"); en=le<u32>(H+"e_n.bin"); el=le<u32>(H+"e_len.bin"); pc=le<u32>(H+"e_pc.bin"); ps=le<u64>(H+"e_ps.bin"); ec=le<u8>(H+"e_c.bin"); em=le<u8>(H+"e_max.bin"); ow=le<u8>(H+"e_ow.bin"); spd=le<u8>(H+"e_spd.bin"); ef=le<u16>(H+"e_f.bin"); P=le<i32>(H+"pts.bin"); pa=le<u32>(H+"pro_a.bin"); pb=le<u32>(H+"pro_b.bin"); qa=le<u32>(H+"pr2_a.bin"); qv=le<u32>(H+"pr2_v.bin"); qb=le<u32>(H+"pr2_b.bin"); da=le<u32>(H+"des_a.bin"); dt=le<u32>(H+"des_t.bin"); }
  void salva(const string&H){ grava(H+"n_la.bin",nla); grava(H+"n_lo.bin",nlo); grava(H+"n_fl.bin",nfl); grava(H+"n_ref.bin",nref); grava(H+"e_a.bin",ea); grava(H+"e_b.bin",eb); grava(H+"e_n.bin",en); grava(H+"e_len.bin",el); grava(H+"e_pc.bin",pc); grava(H+"e_ps.bin",ps); grava(H+"e_c.bin",ec); grava(H+"e_max.bin",em); grava(H+"e_ow.bin",ow); grava(H+"e_spd.bin",spd); grava(H+"e_f.bin",ef); grava(H+"pts.bin",P); grava(H+"pro_a.bin",pa); grava(H+"pro_b.bin",pb); grava(H+"pr2_a.bin",qa); grava(H+"pr2_v.bin",qv); grava(H+"pr2_b.bin",qb); grava(H+"des_a.bin",da); grava(H+"des_t.bin",dt); }
  u32 fim(u32 a) const { return a&1?ea[a>>1]:eb[a>>1]; } u32 ini(u32 a) const { return a&1?eb[a>>1]:ea[a>>1]; }
  bool pode(u32 a) const { u8 o=ow[a>>1]; return !o||(o==1?!(a&1):(a&1)); }
  u8 sai(u32 a) const { return a&1?(u8)(b1[a>>1]+128):b0[a>>1]; } u8 chega(u32 a) const { return a&1?(u8)(b0[a>>1]+128):b1[a>>1]; }
  void prepara(){ size_t n=N(), m=E(); off.assign(n+1,0); adj.resize(2*m); for(size_t e=0;e<m;e++){ off[ea[e]+1]++; off[eb[e]+1]++; } for(size_t i=0;i<n;i++) off[i+1]+=off[i]; { vector<u32> p(off.begin(),off.end()-1); for(size_t e=0;e<m;e++){ adj[p[ea[e]]++]=e*2; adj[p[eb[e]]++]=e*2+1; } }
    b0.resize(m); b1.resize(m); tds.resize(m); nd.assign(n,0);
    for(size_t e=0;e<m;e++){ // rumo medido a ~15 m do nó
      double la=nla[ea[e]]*1e-7, lo=nlo[ea[e]]*1e-7, kx=mxlat(la); double x=0,y=0; for(u32 k=0;k<=pc[e];k++){ i32 a,b; if(k<pc[e]){ a=P[(ps[e]+k)*2]; b=P[(ps[e]+k)*2+1]; } else { a=nla[eb[e]]; b=nlo[eb[e]]; } x=(b*1e-7-lo)*kx; y=(a*1e-7-la)*110574; if(x*x+y*y>=225) break; } b0[e]=rumo(x,y);
      la=nla[eb[e]]*1e-7; lo=nlo[eb[e]]*1e-7; for(int k=(int)pc[e]-1;k>=-1;k--){ i32 a,b; if(k>=0){ a=P[(ps[e]+k)*2]; b=P[(ps[e]+k)*2+1]; } else { a=nla[ea[e]]; b=nlo[ea[e]]; } x=(lo-b*1e-7)*kx; y=(la-a*1e-7)*110574; if(x*x+y*y>=225) break; } b1[e]=rumo(x,y);
      tds[e]=max(1u,(u32)lround(el[e]*3.6/spd[e])); if(ef[e]&F_PORTEIRA) tds[e]+=400; if(ef[e]&F_PEDAGIO) tds[e]+=300; }
    for(size_t v=0;v<n;v++){ u8 r=15; for(u32 i=off[v];i<off[v+1];i++) r=min(r,RANK[ec[adj[i]>>1]]); nd[v]=(nfl[v]&1)|((off[v+1]-off[v]>=3)?2:0)|(r<<2); }
    temP.assign(n,0); proib.reserve(pa.size()*2); for(size_t i=0;i<pa.size();i++){ proib.insert(((u64)pa[i]<<32)|pb[i]); temP[fim(pa[i])]=1; } }
  bool proibido(u32 a,u32 b,u32 v) const { return temP[v]&&proib.count(((u64)a<<32)|b); }
  // custo de passar do arco a para o arco b no nó v, em décimos de segundo
  u32 vira(u32 a,u32 b,u32 v) const { u32 x=a>>1,y=b>>1; u32 c=0; u16 fa=ef[x], fb=ef[y]; if((fb&F_PRIV)&&!(fa&F_PRIV)) c+=3000; if((fb&F_BALSA)&&!(fa&F_BALSA)) c+=9000; u8 n=nd[v]; if(!(n&2)) return c; if((fb&F_LINK)&&!(fa&F_LINK)) c+=70; if(fa&F_ROT) return c+((fb&F_ROT)?0:10); if(fb&F_ROT) return c+30; int ra=RANK[ec[x]], rb=RANK[ec[y]], best=n>>2; if(n&1) c+=80; else if(ra<=1&&rb<=1) c+=0; else if(best<ra) c+=(fa&F_LINK)?10:45; else c+=5; int d=(i8_(sai(b)-chega(a))); int m=abs(d); if(m<25) return c; if(m<43) return c+10; if(m<=100) return c+(d>0?30:((ow[x]&&ow[y])?45:60)); if(m<=115) return c+130; return c+200; }
  static int i8_(int v){ v&=255; return v>=128?v-256:v; }
};
