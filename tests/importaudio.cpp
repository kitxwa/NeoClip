#include "../src/player.hpp"
#include <iostream>
using namespace studio;
// Simulates a phone / external editor export. Keep the fixture local.
int main(){
 try{
  Core core;core.init();
  auto base=(home()/L"../../../build/qa09").lexically_normal();
  auto root=base/("Import_"+stamp());fs::create_directories(root);
  auto path=root/L"external.mp4";
  {
   Input in;in.open(base/L"Replay_20991231_123456.mp4");
   Output out;out.open(path);
   auto v=in.ic->streams[0];ok(in.a.avcodec_parameters_copy(out.add(v->tb)->codec,v->codec),"video parameters");
   Codec encoder;Parameters par;auto p=par.p;p->type=1;p->id=86018;p->format=8;
   p->sampleRate=44100;p->layout={1,1,4,nullptr};p->bitrate=128000;
   encoder.init(lib().avcodec_find_encoder_by_name("aac"),p);encoder.option("time_base","1/44100");encoder.option("flags","+global_header");
   ok(lib().avcodec_open2(encoder.ctx,lib().avcodec_find_encoder_by_name("aac"),nullptr),"AAC");
   Rate tb{1,44100};ok(lib().avcodec_parameters_from_context(out.add(tb)->codec,encoder.ctx),"audio parameters");
   out.begin(path);
   AudioFormat tone;tone.append("anullsrc","r=44100:cl=mono");tone.append("aformat","sample_fmts=fltp");
   tone.append("asetnsamples","n=1024");tone.finishGraph();
   int samples=0;
   while(in.a.av_read_frame(in.ic,in.p)>=0){
    auto pkt=in.p;
    if(!pkt->index){
     double t=secs(pkt->pts,v->tb);if(t>=8.)break;
     in.a.av_packet_rescale_ts(pkt,v->tb,out.oc->streams[0]->tb);ok(in.a.av_interleaved_write_frame(out.oc,pkt),"video");
     while(samples<44100*(t+.02)){
      auto f=tone.converted;ok(tone.a.av_buffersink_get_frame(tone.sink,f),"silent audio");
      ok(lib().av_frame_make_writable(f),"writable");
      for(int k=0;k<f->samples;k++){
       double sec=(samples+k)/44100.;
       ((float*)f->plane[0])[k]=((sec>.65&&sec<2.1)||(sec>3.1&&sec<4.2)||(sec>5.5&&sec<7.3))?float(.12*sin(sec*2340)):0.f;
      }
      f->pts=samples;samples+=f->samples;out.encode(encoder,f,1,tb);lib().av_frame_unref(f);
     }
    }
    in.a.av_packet_unref(pkt);
   }
   out.encode(encoder,nullptr,1,tb);out.end();
  }
  auto shot=preview(path);check(bool(shot.pixels),utf(shot.error));
  Plan plan;plan.source=path;plan.directory=root;plan.to=shot.duration;plan.audio=1;
  // Exercise the same asynchronous source as the clip player. Keep audio delivery
  // active but muted, and discard pixels like the UI after each callback.
  for(double from:{0.,4.}){
   auto p=plan;p.from=from;p.to=from+1.5;
   Player player;auto start=steady_clock::now(),last=start;double first=-1,gap=0,pts=-1;int frames=0;
   player.play(nullptr,p,true);
   while(player.active&&steady_clock::now()-start<seconds(8)){
    {
     std::lock_guard lock(player.guard);
     if(player.pending.pixels){
      auto now=steady_clock::now();
      if(!frames)first=duration<double>(now-start).count();
      else gap=std::max(gap,duration<double>(now-last).count());
      check(player.pending.second>=from-.001&&player.pending.second>pts,"out-of-order video");
      last=now;pts=player.pending.second;++frames;player.pending={};
     }
    }
    Sleep(1);
   }
   check(!player.active&&player.error.empty()&&frames>1&&pts>p.to-.20,"preview stalled");
   std::cout<<"Preview from "<<from<<"s: "<<frames<<" frames, first="<<first<<"s, max gap="<<gap<<"s"<<std::endl;
  }
  Feedback f;
  auto copy=save(plan,f);Input result;result.open(copy);auto s=result.ic->streams[1];
  auto info=(Params*)s->codec;check(info->sampleRate==48000&&info->layout.channels==2,"stereo");
  check(std::abs(result.duration-secs(s->duration,s->tb))<.055,"A/V drift");
  std::cout<<"44.1 kHz mono import / 48 kHz stereo export OK, A/V "<<result.duration<<" / "<<secs(s->duration,s->tb)<<std::endl;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
