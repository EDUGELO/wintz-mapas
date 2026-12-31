package com.wintz.myspin;
import java.io.*; import java.nio.*; import java.nio.file.*; import java.util.*;
/** faixas (turn:lanes) e número de faixas do OpenStreetMap encostados no mapa de rotas: GeraFaixas rotas_br.wrt extras/ faixas_br.bin pistas_br.bin */
public class GeraFaixas {
  static ByteBuffer le(String d,String n) throws IOException { return ByteBuffer.wrap(Files.readAllBytes(Paths.get(d,n+".bin"))).order(ByteOrder.LITTLE_ENDIAN); }
  static WMalha m;
  static final class Chega { double rumo, resta, nota; boolean mao; }
  /** rua que chega em (la,lo) vindo de (la0,lo0) */
  static Chega chega(double la,double lo,double la0,double lo0) throws IOException {
    double kx=111320*Math.cos(Math.toRadians(la)), ky=110574; Chega b=null;
    for(WMalha.Perto p:m.perto(la,lo,5,8)){ WMalha.Bl bl=p.bl; int i=p.i, np=m.meio(bl,i); double[] X=new double[np+2], Y=new double[np+2]; X[0]=(WMalha.lon(bl.ax[i])-lo)*kx; Y[0]=(WMalha.lat(bl.ay[i])-la)*ky; for(int j=0;j<np;j++){ X[j+1]=(WMalha.lon(m.tx[j])-lo)*kx; Y[j+1]=(WMalha.lat(m.ty[j])-la)*ky; } X[np+1]=(WMalha.lon(bl.bx[i])-lo)*kx; Y[np+1]=(WMalha.lat(bl.by[i])-la)*ky;
      boolean mao=(bl.f1[i]&WMalha.MAO)!=0; double px=(lo0-lo)*kx, py=(la0-la)*ky;
      for(int s=0;s<(mao?1:2);s++){ if(s==1){ for(int a=0,z=np+1;a<z;a++,z--){ double t=X[a]; X[a]=X[z]; X[z]=t; t=Y[a]; Y[a]=Y[z]; Y[z]=t; } }
        double tot=0; for(int j=1;j<np+2;j++) tot+=Math.hypot(X[j]-X[j-1],Y[j]-Y[j-1]); double pos=(s==0?p.frac:1-p.frac)*tot; if(pos<2) continue;             // começa aqui: sai, não chega
        double alvo=Math.max(0,pos-12), ac=0, ux=X[0], uy=Y[0], dMin=1e18; for(int j=1;j<np+2;j++){ double vx=X[j]-X[j-1], vy=Y[j]-Y[j-1], L=Math.hypot(vx,vy); if(L==0) continue; if(ac<=alvo&&alvo<=ac+L){ double f=(alvo-ac)/L; ux=X[j-1]+vx*f; uy=Y[j-1]+vy*f; } if(ac<pos){ double lim=Math.min(1,(pos-ac)/L), f=((px-X[j-1])*vx+(py-Y[j-1])*vy)/(L*L); f=Math.max(0,Math.min(lim,f)); dMin=Math.min(dMin,Math.hypot(px-X[j-1]-vx*f,py-Y[j-1]-vy*f)); } ac+=L; }
        double r=Math.toDegrees(Math.atan2(-ux,-uy)); double nota; if(dMin<4) nota=dMin; else { double d1=Math.toDegrees(Math.atan2(-px,-py)), d2=Math.toDegrees(Math.atan2(-X[0],-Y[0])); double dif=WRota.dif(d1,d2); if(dif>60) continue; nota=10+dif; }
        if(b==null||nota<b.nota){ b=new Chega(); b.nota=nota; b.rumo=(r+360)%360; b.mao=mao; b.resta=tot-pos; } } }
    return b; }
  static final class Reg { int y,x,r,t; }
  static void grava(String f,List<Reg> l,List<String> tx) throws IOException { l.sort((a,b)->a.y!=b.y?Integer.compare(a.y,b.y):Integer.compare(a.x,b.x)); byte[] t=String.join("\n",tx).getBytes("UTF-8"); ByteBuffer o=ByteBuffer.allocate(16+l.size()*12+t.length).order(ByteOrder.LITTLE_ENDIAN); o.putInt(0x31584657).putInt(l.size()).putInt(tx.size()).putInt(t.length); for(Reg r:l) o.putInt(r.y).putInt(r.x).put((byte)r.r).put((byte)0).putShort((short)r.t); o.put(t); Files.write(Paths.get(f),o.array()); }
  static Map<String,Integer> ind=new HashMap<>(); static List<String> tab=new ArrayList<>();
  static int id(String s){ Integer i=ind.get(s); if(i==null){ i=tab.size(); ind.put(s,i); tab.add(s); } return i; }
  static Reg reg(double la,double lo,double r,int t){ Reg g=new Reg(); g.y=(int)Math.round(la*1e6); g.x=(int)Math.round(lo*1e6); g.r=(int)Math.round(r*256/360)&255; g.t=t; return g; }
  static String limpa(String s){ StringBuilder b=new StringBuilder(); boolean pri=true; for(String f:s.split("\\|",-1)){ if(!pri) b.append((char)124); pri=false; StringBuilder q=new StringBuilder(); for(String d:f.split(";")){ d=d.trim(); if(d.isEmpty()||d.equals("none")) continue; if(!d.matches("through|left|right|slight_left|slight_right|sharp_left|sharp_right|reverse|merge_to_left|merge_to_right")) return null; if(q.length()>0) q.append((char)59); q.append(d); } b.append(q.length()==0?"none":q.toString()); } return b.toString(); }
  public static void main(String[] a) throws Exception {
    WLog.mudo=true; WRota ro=new WRota(new File(a[0])); ro.open(); m=ro.m; String d=a[1]; ByteBuffer x0=le(d,"via_x0"),y0=le(d,"via_y0"),x1=le(d,"via_x1"),y1=le(d,"via_y1"),l=le(d,"via_l"),lf=le(d,"via_lf"),lb=le(d,"via_lb"),t=le(d,"via_t"),tf=le(d,"via_tf"),tb=le(d,"via_tb"),of=le(d,"txt_off"); byte[] tx=Files.readAllBytes(Paths.get(d,"txt.bin")); int n=l.capacity(), nt=of.capacity()/4-1; String[] T=new String[nt]; for(int i=0;i<nt;i++) T[i]=limpa(new String(tx,of.getInt(4*i),of.getInt(4*i+4)-of.getInt(4*i),"UTF-8"));
    List<Reg> F=new ArrayList<>(), P=new ArrayList<>(); List<String> np=new ArrayList<>(); for(int i=0;i<=8;i++) np.add(""+i); Integer[] ord=new Integer[n]; for(int i=0;i<n;i++) ord[i]=i; Arrays.sort(ord,(p,q)->{ int c=Integer.compare(y0.getInt(4*p)/2000000,y0.getInt(4*q)/2000000); return c!=0?c:Integer.compare(x0.getInt(4*p),x0.getInt(4*q)); });
    int sem=0, ruim=0, longe=0, amb=0; long t0=System.currentTimeMillis();
    for(int o:ord){ double a0=y0.getInt(4*o)/1e7,o0=x0.getInt(4*o)/1e7,a1=y1.getInt(4*o)/1e7,o1=x1.getInt(4*o)/1e7; int it=t.getInt(4*o), If=tf.getInt(4*o), ib=tb.getInt(4*o), L=l.get(o)&255, Lf=lf.get(o)&255, Lb=lb.get(o)&255; boolean fx=it>0||If>0||ib>0; if(!fx&&L<2&&Lf<2&&Lb<2) continue;
      Chega f=chega(a1,o1,a0,o0);
      if(f==null){ if(fx) sem++; } else { if(fx&&(If>0||it>0)){ int q=If>0?If:it; if(If==0&&!f.mao&&L>0&&T[q]!=null&&T[q].split("\\|",-1).length>=L){ amb++; } else if(T[q]==null) ruim++; else if(f.resta>90) longe++; else F.add(reg(a1,o1,f.rumo,id(T[q]))); }
        int k=f.mao?L:Lf>0?Lf:L>=4&&L%2==0?L/2:0; if(k>=2&&f.resta<=60) P.add(reg(a1,o1,f.rumo,Math.min(8,k))); }
      if(ib>0||Lb>=2||(L>=4&&f!=null&&!f.mao)){ Chega g=chega(a0,o0,a1,o1); if(g!=null&&!g.mao){ if(ib>0){ if(T[ib]==null) ruim++; else if(g.resta>90) longe++; else F.add(reg(a0,o0,g.rumo,id(T[ib]))); } int k=Lb>0?Lb:L>=4&&L%2==0?L/2:0; if(k>=2&&g.resta<=60) P.add(reg(a0,o0,g.rumo,Math.min(8,k))); } else if(ib>0) sem++; } }
    grava(a[2],F,tab); grava(a[3],P,np); System.out.println("faixas "+F.size()+" (sem rua "+sem+", texto ruim "+ruim+", longe do cruzamento "+longe+", ambiguas "+amb+") textos "+tab.size()+"; numero de faixas "+P.size()+"; "+(System.currentTimeMillis()-t0)/1000+" s"); }
}
