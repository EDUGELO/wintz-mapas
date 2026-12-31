#pragma once
#include "comum.h"
// ---- texto ----
static const char* C3="aaaaaaaceeeeiiiidnooooo ouuuuytsaaaaaaaceeeeiiiidnooooo ouuuuyty";
// letras simples: minúsculas sem acento, separadas por um espaço
static string simples(const string&s){ string o; o.reserve(s.size()); auto esp=[&](){ if(!o.empty()&&o.back()!=' ') o+=' '; }; for(size_t i=0;i<s.size();i++){ u8 c=s[i]; if(c<128){ if(c>='A'&&c<='Z') o+=c+32; else if((c>='a'&&c<='z')||(c>='0'&&c<='9')) o+=c; else if(c=='\'') ; else esp(); } else if(c==0xC3&&i+1<s.size()){ char m=C3[(u8)s[++i]&63]; if(m==' ') esp(); else o+=m; } else if(c==0xC2&&i+1<s.size()){ u8 d=s[++i]; if(d==0xAA) o+='a'; else if(d==0xBA) o+='o'; else if(d==0xB4) ; else esp(); } else { while(i+1<s.size()&&((u8)s[i+1]&0xC0)==0x80) i++; if(c==0xE2) ; esp(); } } while(!o.empty()&&o.back()==' ') o.pop_back(); return o; }
// forma dobrada para comparar: ph=f, th=t, y=i, z=s, w=v, k=c, letra dobrada = uma
static string dobra(const string&s0){ string s=simples(s0), o; o.reserve(s.size()); char ant=0; size_t ini=0; for(char c:s){ if(c==' '){ o+=' '; ini=o.size(); ant=0; continue; } if(c=='h'&&ant=='p'){ if(o.size()>ini) o.back()='f'; if(o.size()>ini+1&&o[o.size()-2]=='f') o.pop_back(); ant='h'; continue; } if(c=='h'&&ant=='t'){ ant='h'; continue; } char m=c=='y'?'i':c=='z'?'s':c=='w'?'v':c=='k'?'c':c; if(m>='a'&&o.size()>ini&&o.back()==m){ ant=c; continue; } o+=m; ant=c; } return o; }
static vector<string> palavras(const string&s){ vector<string> v; size_t i=0; while(i<s.size()){ size_t j=s.find(' ',i); if(j==string::npos) j=s.size(); if(j>i) v.push_back(s.substr(i,j-i)); i=j+1; } return v; }
static bool vazia(const string&w){ static const unordered_set<string> S={"de","da","do","das","dos","e"}; return S.count(w)>0; }
