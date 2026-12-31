#include "../dsp/Tuner.h"
#include <cstdio>
#include <memory>
#include <string>
#include <chrono>
int main(int c,char**v){ auto ep=std::make_unique<voice::Engine>(); auto&e=*ep; double sr=48000; auto&s=e.set; s.scale=voice::CHROMATIC; s.retune=1; s.human=0; s.harmony=1; s.vibrato=0; int block=64;
 for(int i=3;i<c;i++){ std::string a=v[i]; auto k=a.substr(0,a.find('=')); float x=std::stof(a.substr(a.find('=')+1)); if(k=="bend")s.bend=x; if(k=="bpm")s.bpm=x; if(k=="key")s.key=(int)x; if(k=="scale")s.scale=(int)x; if(k=="retune")s.retune=x; if(k=="amount")s.amount=x; if(k=="throat")s.throat=x; if(k=="h1")s.steps[0]=(int)x; if(k=="h2")s.steps[1]=(int)x; if(k=="lead")s.lead=x; if(k=="sr")sr=x; if(k=="live")s.live=x>0; if(k=="vibrato")s.vibrato=x; if(k=="human")s.human=x; if(k=="block")block=(int)x; if(k=="mute")s.mute=(unsigned)x; if(k=="harmony")s.harmony=x; if(k=="autokey")s.autoKey=x>0; if(k=="width")s.width=x;}
 std::vector<float> x; FILE*f=fopen(v[1],"rb"); float b[4096]; size_t n; while((n=fread(b,4,4096,f))) x.insert(x.end(),b,b+n); fclose(f);
 e.prepare(sr,s.live); int lat=e.latencySamples(); if(s.lead==0&&s.live) lat+=e.harmonyLate();
 size_t N=x.size(); x.resize(N+lat+block*2,0.f); auto r=x; auto t0=std::chrono::steady_clock::now();
 for(size_t i=0;i+block<=x.size();i+=block) e.process(&x[i],&r[i],block);
 double el=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
 FILE*t=fopen((std::string(v[2])+".txt").c_str(),"w"); uint32_t at=e.dotAt; int hop=(int)std::lround(sr/1000); for(uint32_t q=at>8192?at-8192:0;q<at;q++){auto&d=e.dots[q%8192]; fprintf(t,"%u %.5f %.5f %.3f\n",q*hop,d.sung.load(),d.tuned.load(),d.note.load());} fclose(t);
 f=fopen(v[2],"wb"); fwrite(&x[lat],4,N,f); fclose(f); f=fopen((std::string(v[2])+".r").c_str(),"wb"); fwrite(&r[lat],4,N,f); fclose(f); fprintf(stderr,"key %d ",e.foundKey.load()); fprintf(stderr,"latency %d (%.2f ms) harm late %.1f ms, cpu %.2f %%\n",e.latencySamples(),e.latencySamples()/sr*1000,e.harmonyLate()/sr*1000,100*el/(x.size()/sr)); }
