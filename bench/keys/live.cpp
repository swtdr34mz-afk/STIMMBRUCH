#include "../../dsp/KeyEar.h"
#include <cstdio>
#include <memory>
int main(int c,char**v){ for(int a=1;a<c;a++){ FILE*f=fopen(v[a],"rb"); float h[2]; fread(h,4,2,f); double sr=h[0],bpm=h[1]; std::vector<float> x; float b[4096]; size_t n; while((n=fread(b,4,4096,f))) x.insert(x.end(),b,b+n); fclose(f);
 auto e=std::make_unique<voice::KeyEar>(); e->prepare(sr); double st=bpm/60/sr; printf("LIVE"); for(size_t i=0;i+256<=x.size();i+=256){ e->process(&x[i],nullptr,256,i*st,st); if((i/256)%19==0) printf(" %d",e->key.load()); } printf("\nSONG"); for(int q=0;q<x.size()*st;q++) printf(" %d",e->keyAt(q)); printf("\n"); } }
