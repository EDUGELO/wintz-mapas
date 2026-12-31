package com.wintz.myspin;
import java.io.*; import java.nio.*; import java.nio.file.*; import java.util.*;
/** semáforos, pedágios, radares e lombadas do Brasil num arquivo só: GeraAlertas rotas_br.wrt extras/ pontos.bin radares.bin saida.bin */
public class GeraAlertas {
  static final class P { double la,lo; int t,l,h=255; }
  static List<P> app(String f) throws IOException { ByteBuffer b=ByteBuffer.wrap(Files.readAllBytes(Paths.get(f))).order(ByteOrder.LITTLE_ENDIAN); int n=b.getInt(); List<P> r=new ArrayList<>(); for(int i=0;i<n;i++){ P p=new P(); p.la=b.getInt()/1e6; p.lo=b.getInt()/1e6; p.t=b.get()&255; p.l=b.get()&255; r.add(p); } return r; }
  static ByteBuffer le(String d,String n) throws IOException { return ByteBuffer.wrap(Files.readAllBytes(Paths.get(d,n+".bin"))).order(ByteOrder.LITTLE_ENDIAN); }
  static double dist(P a,P b){ return Math.hypot((a.lo-b.lo)*111320*Math.cos(Math.toRadians(a.la)),(a.la-b.la)*110574); }
  static final class Grade { final Map<Long,List<P>> g=new HashMap<>(); static final double C=0.002; long k(double la,double lo){ return ((long)Math.floor(la/C)<<32)^((long)Math.floor(lo/C)&0xffffffffL); } void poe(P p){ g.computeIfAbsent(k(p.la,p.lo),z->new ArrayList<>()).add(p); }
    P perto(P q,double m,boolean radar){ P b=null; double bd=m; for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++){ List<P> l=g.get(k(q.la+i*C,q.lo+j*C)); if(l!=null) for(P p:l) if(radar?(p.t>=10&&p.t<30):p.t==q.t){ double d=dist(p,q); if(d<bd){ bd=d; b=p; } } } return b; } }
  public static void main(String[] a) throws Exception {
    WLog.mudo=true; WRota ro=new WRota(new File(a[0])); ro.open(); WMalha m=ro.m; String d=a[1]; ByteBuffer x=le(d,"pt_x"),y=le(d,"pt_y"),t=le(d,"pt_t"),mx=le(d,"pt_mx"); int n=t.capacity(); List<P> L=new ArrayList<>(); Grade G=new Grade(); int rep=0;
    for(int i=0;i<n;i++){ P p=new P(); p.la=y.getInt(4*i)/1e7; p.lo=x.getInt(4*i)/1e7; p.t=t.get(i)&255; p.l=mx.get(i)&255; if(p.t==31) continue; if(p.t!=10&&p.t!=12) p.l=0; if(p.l>120||p.l%10!=0) p.l=0; if(p.t>=10&&p.t<30&&G.perto(p,6,true)!=null){ rep++; continue; } L.add(p); G.poe(p); }
    int osm=L.size(), novos=0, casou=0; if(new File(a[2]).exists()) for(P p:app(a[2])) if(G.perto(p,20,false)==null){ L.add(p); G.poe(p); novos++; }
    if(new File(a[3]).exists()) for(P p:app(a[3])){ P q=G.perto(p,150,true); if(q!=null&&(q.l==0||q.l==p.l)){ casou++; if(q.l==0) q.l=p.l; if(p.t==11) q.t=11; continue; } L.add(p); G.poe(p); novos++; }
    L.sort((p,q)->{ int c=Double.compare(Math.floor(p.la/0.05),Math.floor(q.la/0.05)); return c!=0?c:Double.compare(p.lo,q.lo); }); int mao=0, sem=0; long t0=System.currentTimeMillis();
    for(P p:L){ List<WMalha.Perto> r=m.perto(p.la,p.lo,40,1); boolean radar=p.t>=10&&p.t<30; if(r.isEmpty()||(p.t==30&&r.get(0).dist>10)){ sem++; p.t=0; continue; } WMalha.Perto e=r.get(0); if(e.dist<=(radar?30:10)&&(e.bl.f1[e.i]&WMalha.MAO)!=0){ p.h=((int)Math.round(e.rumo/2))%180; mao++; } }
    L.removeIf(p->p.t==0); L.sort((p,q)->p.la!=q.la?Double.compare(p.la,q.la):Double.compare(p.lo,q.lo)); ByteBuffer o=ByteBuffer.allocate(8+12*L.size()).order(ByteOrder.LITTLE_ENDIAN); o.putInt(0x31424157).putInt(L.size()); Map<Integer,int[]> ct=new TreeMap<>(); for(P p:L){ o.putInt((int)Math.round(p.la*1e6)).putInt((int)Math.round(p.lo*1e6)).put((byte)p.t).put((byte)p.l).put((byte)p.h).put((byte)0); int[] c=ct.computeIfAbsent(p.t,z->new int[3]); c[0]++; if(p.l>0) c[1]++; if(p.h!=255) c[2]++; }
    Files.write(Paths.get(a[4]),o.array()); System.out.println(L.size()+" pontos: "+osm+" do mapa aberto, "+novos+" só do app, "+casou+" radares iguais, "+rep+" repetidos; em mão única "+mao+", fora do Brasil ou de rua "+sem+"; "+(System.currentTimeMillis()-t0)/1000+" s"); for(Map.Entry<Integer,int[]> e:ct.entrySet()) System.out.println("  tipo "+e.getKey()+": "+e.getValue()[0]+", com limite "+e.getValue()[1]+", com sentido "+e.getValue()[2]);
    int[] mt=new int[40]; for(P p:L) if(p.la>-18.1&&p.la<-7.3&&p.lo>-61.7&&p.lo<-50.2) mt[p.t]++; System.out.println("  caixa de Mato Grosso: semáforos "+mt[1]+", pedágios "+mt[2]+", radares "+(mt[10]+mt[11]+mt[12])+", lombadas "+mt[30]); }
}
