#include "../../dsp/KeyEar.h"
#include <cstdio>
#include <memory>
int main(int c,char**v){ for(int a=1;a<c;a++){ FILE*f=fopen(v[a],"rb"); float h[2]; if(fread(h,4,2,f)!=2) return 1; double sr=h[0],bpm=h[1]; std::vector<float> x; float b[4096]; size_t n; while((n=fread(b,4,4096,f))) x.insert(x.end(),b,b+n); fclose(f);
 auto e=std::make_unique<voice::NoteEar>(); e->prepare(sr); size_t beats=(size_t)(x.size()/sr*bpm/60)+1; std::vector<voice::Notes> st(beats); std::vector<float> w(beats,0);
 for(size_t i=0;i+256<=x.size();i+=256) e->process(&x[i],nullptr,256,[&](int j,const voice::Notes& q){ double t=(i+j)/sr-e->seconds(); if(t<0) return; size_t k=(size_t)(t*bpm/60); if(k<beats){ for(int z=0;z<12;z++) st[k][z]+=q[z]; w[k]+=1; } });
 for(size_t k=0;k<beats;k++) if(w[k]>0) for(auto& z:st[k]) z/=w[k];
 auto r=voice::keysOf(st,w); printf("LIVE"); for(size_t i=0,m=0;i+256<=x.size();i+=256,m++) if(m%19==0) printf(" %d",r[(size_t)(i/sr*bpm/60)]); printf("\nSONG"); for(int q:r) printf(" %d",q); printf("\n"); } }
