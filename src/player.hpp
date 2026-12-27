#pragma once
#include "studio.hpp"
#include <mmsystem.h>
namespace studio{
constexpr UINT FRAME_READY=WM_APP+43;
// The preview never sends samples to the recording graph. It uses the
// default playback endpoint only while the user is playing a clip.
struct Speaker {
 HWAVEOUT device{};
 struct Slot {WAVEHDR header{};short data[2048];};
 std::array<Slot,10> slots{};unsigned next=0;
 bool start(){
  WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,48000,192000,4,16,0};
  return waveOutOpen(&device,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)==MMSYSERR_NOERROR;
 }
 void submit(const AudioMix::Block&block,int length,std::atomic<bool>&cancel,int volume){
  auto&slot=slots[next++%slots.size()];auto&h=slot.header;
  if(h.dwFlags&WHDR_PREPARED){
   while((h.dwFlags&WHDR_INQUEUE)&&!cancel)Sleep(2);
   if(cancel)return;waveOutUnprepareHeader(device,&h,sizeof(h));
  }
  for(int j=0;j<length;j++)for(int k=0;k<2;k++)slot.data[2*j+k]=short(std::clamp(block.samples[k][j]*volume*.01f,-1.f,1.f)*32767);
  h={};h.lpData=(char*)slot.data;h.dwBufferLength=length*4;
  if(!waveOutPrepareHeader(device,&h,sizeof(h)))waveOutWrite(device,&h,sizeof(h));
 }
 ~Speaker(){
  if(!device)return;waveOutReset(device);
  for(auto&slot:slots)if(slot.header.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(device,&slot.header,sizeof(slot.header));
  waveOutClose(device);
 }
};
// Imported MP4s may store more than a second of audio before the next
// video packet. An occupied waveOut buffer must never block video decoding.
struct PreviewAudioStream {
 std::atomic<bool> stop{false},ready{false},go{false};
 std::thread thread;
 wstring error;
 void open(const Plan&plan,std::atomic<int>&gain){
  thread=std::thread([this,&plan,&gain]{
   try{
    Speaker sound;if(!sound.start()){ready=true;return;}
    Input audio;audio.open(plan.source,true);audio.seek(plan.from);
    AudioMix mix;Output unused;
    waveOutPause(sound.device);bool started=false;
    auto sync=[&]{
     if(started)return;
     ready=true;while(!stop&&!go)Sleep(1);
     if(!stop)waveOutRestart(sound.device);started=true;
    };
    mix.monitor=[&](auto&b,int n){
     if(stop)return;
     sound.submit(b,n,stop,gain.load());
     if(sound.next>=5)sync();
    };
    mix.start(audio,unused,plan,0);
    while(!stop&&audio.a.av_read_frame(audio.ic,audio.p)>=0){
     auto p=audio.p;int id=p->index;
     if(id>0&&id<=audio.audio){
      if(secs(p->pts,audio.ic->streams[id]->tb)>plan.to+.28)break;
      mix.packet(audio,unused,plan,p);
     }
     audio.a.av_packet_unref(p);
    }
    if(!stop){
     mix.drain(audio,unused,plan);
     if(mix.seen)mix.flush(unused,mix.total);
     sync();while(!stop)Sleep(4);
    }
   }catch(const std::exception&e){error=wide(e.what());ready=true;}
  });
 }
 void close(){stop=true;if(thread.joinable())thread.join();}
 ~PreviewAudioStream(){close();}
};
struct Player {
 std::atomic<int> gain{100};std::thread thread;std::atomic<bool> cancel{false},active{false};
 std::mutex guard;Shot pending;wstring error;
 void stop(){
  cancel=true;if(thread.joinable())thread.join();active=false;
  std::lock_guard lock(guard);pending={};error.clear();
 }
 ~Player(){stop();}
 void play(HWND h,Plan plan,bool silent){
  stop();gain=silent?0:plan.master;plan.master=100;cancel=false;active=true;
  thread=std::thread([this,h,plan,silent]{
   try{
    PreviewAudioStream audio;audio.open(plan,gain);
    Input in;in.open(plan.source,true);Codec decoder;decoder.decoder(in.ic->streams[0],true);Scale scale;
    in.seek(plan.from);
    steady_clock::time_point start{};
    auto elapsed=[&]{return duration<double>(steady_clock::now()-start).count();};
    auto waitUntil=[&](double at){
     if(!start.time_since_epoch().count()){
      auto deadline=steady_clock::now()+milliseconds(300);
      while(!audio.ready&&!cancel&&steady_clock::now()<deadline)Sleep(1);
      start=steady_clock::now();audio.go=true;
     }
     while(!cancel&&elapsed()+.001<at)Sleep(1);
    };
    const double interval=1./(in.width*in.height>3000000?30:60);
    double next=plan.from;
    auto video=[&](Frame*f){
     double time=secs(f->pts,in.tb);
     if(cancel||time<plan.from-.0001||time>=plan.to||time+.0005<next)return;
     if(start.time_since_epoch().count()&&time+.085<plan.from+elapsed())return;
     next=std::max(next+interval,time+interval*.5);
     Shot v;v.path=plan.source;v.second=time;
     double ratio=std::min({1.,768./f->width,432./f->height});
     v.w=even(f->width*ratio);v.h=even(f->height*ratio);
     v.pixels=std::make_shared<std::vector<unsigned char>>(v.w*v.h*4+128);
     uint8_t*data[4]={v.pixels->data()};int stride[4]={v.w*4};
     scale.convert(f,v.w,v.h,28,data,stride);
     waitUntil(time-plan.from);if(cancel)return;
     bool signal;
     {std::lock_guard lock(guard);signal=!pending.pixels;pending=std::move(v);}
     if(signal&&h)PostMessageW(h,FRAME_READY,0,0);
    };
    while(!cancel&&in.a.av_read_frame(in.ic,in.p)>=0){
     auto p=in.p;
     if(!p->index){if(secs(p->pts,in.tb)>plan.to+.35)break;decoder.decode(p,video);}
     in.a.av_packet_unref(p);
    }
    if(!cancel){decoder.decode(nullptr,video);waitUntil(plan.to-plan.from);}
    audio.close();
    if(!audio.error.empty()&&!cancel){std::lock_guard lock(guard);error=audio.error;}
   }catch(const std::exception&e){std::lock_guard lock(guard);error=wide(e.what());}
   active=false;if(h)PostMessageW(h,FRAME_READY,0,0);
  });
 }
};
}
