#define main smoke_main
#include "smoke.cpp"
#undef main
int main(){
 try{
  Core core;core.init();
  auto list=choices("window_capture","window");
  std::cout<<"Audio window choices "<<list.size()<<std::endl;
  Config c;c.generated=true;c.applications=true;c.apps={"Game","Chat","Music","Browser"};c.mic=true;c.mix=true;
  c.folder=(home()/L"../../../build/test").lexically_normal();c.seconds=5;c.fps=120;c.bitrate=18;
  Capture cap;cap.beginChecked(c,true);
  for(unsigned i=0;i<5;++i){
   auto p=diagnosticAudio(c.folder,i,true);
   if(i==4)cap.mic=p;else if(i==0)cap.sys=p;else cap.extra[i-1]=p;
   cap.route(p,i==4,.3f,i==4?0:i);
   auto mask=c.mask(i==4,i);check(mask==(1u|(2u<<i)),"mixer mask");
  }
  cap.beginRecord(c);
  auto start=cap.since;
  int i=0;
  for(double t:{5.5,8.4,14.4}){
   while(duration<double>(steady_clock::now()-start).count()<t)Sleep(10);
   int n=i==0?4:i==1?2:5;
   cap.save(n);while(!cap.poll())Sleep(20);
   auto info=cap.latestInfo;
   std::cout<<"span "<<n<<" -> "<<info.seconds<<"s, "<<info.audio<<" tracks "<<path8(cap.latest)<<std::endl;
   check(std::abs(info.seconds-n)<.16&&info.audio==6,"invalid length or track count");
   check(cap.replay()&&cap.recording()&&start==cap.since,"interrupted");i++;
  }
  cap.stopRecord();cap.stopBuffer();std::cout<<"Routes OK"<<std::endl;
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
