#include "../src/engine.hpp"
int main(int argc,char**argv){
 try{
  Core core;core.init();
  Config cfg;cfg.generated=true;cfg.mic=true;
  cfg.folder=(home()/L"../../../build/test").lexically_normal();
  cfg.seconds=argc>1&&string(argv[1])=="daily"?180:argc>1&&string(argv[1])=="long"?120:5;
  cfg.separate=argc<2||(string(argv[1])!="rolling"&&string(argv[1])!="daily");
  cfg.bitrate=20;
  const double times[]={2.23,5.46,7.22+cfg.seconds,10.89+cfg.seconds};
  Capture cap;cap.beginChecked(cfg,true);
  const auto start=cap.since;
  int i=0,frame=0;
  bool record=false;fs::path previous;uintmax_t bytes=0;
  while(i<4){
   double t=duration<double>(steady_clock::now()-start).count();
   check(cap.replay()&&cap.since==start,"replay restarted");
   check(t<times[3]+30,"save timeout");
   Data d;d.num("color",0xff000000|((unsigned(frame++)*1268761u)&0xffffff));obs_source_update(cap.src,d.p);
   if(!record&&t>1){cap.beginRecord(cfg);record=true;}
   if(t>times[i]&&!cap.saving)cap.save();
   if(cap.poll()){
    if(!previous.empty())check(previous!=cap.latest&&fs::file_size(previous)==bytes,"previous replay changed");
    previous=cap.latest;bytes=fs::file_size(previous);
    auto length=cap.latestInfo.seconds;
    auto expect=std::min(double(cfg.seconds),times[i]-(cfg.separate&&i?times[i-1]:0));
    std::cout<<path8(cap.latest)<<" at "<<t<<" duration "<<length<<" target "<<expect<<" tracks "<<cap.latestInfo.audio<<std::endl;
    check(cap.latestInfo.audio==2&&length>=expect-.25&&length<=expect+(expect==cfg.seconds?1.12:.25),"wrong clip length");
    if(i<2)check(cap.recording(),"manual recording stopped");
    if(i==1){cap.stopRecord();std::cout<<path8(cap.latest)<<std::endl;}
    ++i;
   }
   Sleep(7);
  }
  std::cout<<"Still running after "<<duration<double>(steady_clock::now()-start).count()<<" seconds / lag "<<obs_get_lagged_frames()-cap.firstLag<<std::endl;
  cap.stopBuffer();return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
