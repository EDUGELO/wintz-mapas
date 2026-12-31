#pragma once
#include <bits/stdc++.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64; typedef int32_t i32; typedef int64_t i64;
using namespace std;
template<class T> struct Map { const T* p=nullptr; size_t n=0; const T& operator[](size_t i) const { return p[i]; }
  explicit Map(const string& f, bool opc=false) { int fd=open(f.c_str(),O_RDONLY); if(fd<0){ if(opc) return; fprintf(stderr,"falta %s\n",f.c_str()); exit(1);} struct stat s; fstat(fd,&s); n=s.st_size/sizeof(T); if(n){ p=(const T*)mmap(0,s.st_size,PROT_READ,MAP_PRIVATE,fd,0);} close(fd);} };
template<class T> void grava(const string& f, const vector<T>& v){ FILE* o=fopen(f.c_str(),"wb"); if(!o){perror(f.c_str());exit(1);} size_t k=fwrite(v.data(),sizeof(T),v.size(),o); if(k!=v.size()){perror("write");exit(1);} fclose(o);}
template<class T> vector<T> le(const string& f){ Map<T> m(f); return vector<T>(m.p,m.p+m.n); }
static double T0=0; static double agora(){ timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+t.tv_nsec*1e-9; }
#define DIZ(...) do{ if(T0==0) T0=agora(); fprintf(stderr,"[%6.1fs] ",agora()-T0); fprintf(stderr,__VA_ARGS__); fputc('\n',stderr);}while(0)
// classes: 0 motorway 1 trunk 2 primary 3 secondary 4 tertiary 5 residential 6 living 7 unclassified 8 service 9 track 10 unknown 11 ferry
enum { F_LINK=1, F_PONTE=2, F_TUNEL=4, F_TERRA=8, F_PISO_CONHECIDO=16, F_PRIV=32, F_ROT=64, F_PEDAGIO=128, F_PORTEIRA=256, F_URB=512, F_PEQ=1024, F_BALSA=2048 };
// ordem de importância da via (menor = mais importante)
static const u8 RANK[12]={0,1,2,3,4,6,8,5,8,9,7,3};
static inline double mxlat(double lat){ return 111320*cos(lat*M_PI/180); }
static inline double distm(double la1,double lo1,double la2,double lo2){ double kx=mxlat((la1+la2)/2); double dx=(lo2-lo1)*kx, dy=(la2-la1)*110574; return sqrt(dx*dx+dy*dy); }
