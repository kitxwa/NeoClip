// Run with the first Replay from: smoke 60 2 4 dual interval
#include "../src/studio.hpp"
using namespace studio;
struct Spectrum{
 double sine[2]{},cosine[2]{};long long frames=0;
 void add(float value){
  for(int n=0;n<2;n++){
   double a=(n+1)*6.28318530718*(frames%96)/96;
   sine[n]+=value*std::sin(a);cosine[n]+=value*std::cos(a);
  }
  ++frames;
 }
 double power(int n)const{return std::hypot(sine[n],cosine[n])/std::max(1LL,frames);}
};
int wmain(int argc,wchar_t**argv){
 try{
  check(argc==2,"pass a 500/1000 Hz synthetic replay");Core core;core.init();
  Plan job;job.source=argv[1];auto shot=preview(job.source);
  check(shot.audio==2&&shot.duration>1,"dual test input");
  job.directory=(home()/L"../../../build/test/audio").lexically_normal();job.to=shot.duration;
  for(unsigned mask:{3u,1u,2u}){
   job.audio=mask;Feedback f;auto output=save(job,f);
   Input in;in.open(output);check(in.audio==1,"one stream expected");
   Codec decoder;decoder.decoder(in.ic->streams[1]);
   Spectrum side[2];auto read=[&](Frame*frame){
    for(int k=0;k<frame->samples;k++)for(int j=0;j<2;j++)
      side[j].add(reinterpret_cast<float*>(frame->plane[j])[k]);
   };
   while(in.a.av_read_frame(in.ic,in.p)>=0){
    if(in.p->index==1)decoder.decode(in.p,read);
    in.a.av_packet_unref(in.p);
   }
   decoder.decode(nullptr,read);
   for(auto&channel:side){
    std::cout<<"mix="<<mask<<" PC 500 Hz="<<channel.power(0)<<" mic 1 kHz="<<channel.power(1)<<std::endl;
    for(int j=0;j<2;j++)check((mask&(1<<j))?channel.power(j)>.002:channel.power(j)<.0008,"missing signal or disabled track leaked into output");
   }
  }
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
