#include "../src/engine.hpp"
// Use a local test video as a private source, with no speakers or monitor input.
int main(int argc,char**argv){
 try{
  auto path=argc>1?fs::absolute(argv[1]):fs::path{};
  Core core;core.init();
  Config cfg;cfg.generated=true;cfg.system=false;cfg.seconds=5;
  cfg.folder=(home()/L"../../../build/test").lexically_normal();
  Capture cap;cap.beginChecked(cfg,true);
  check(cap.reader.attached,"telemetry unavailable");
  if(!path.empty()){
   Data settings;settings.str("local_file",path8(path));settings.flag("is_local_file",true);
   settings.flag("looping",false);
   auto source=obs_source_create_private("ffmpeg_source","HUD test",settings.p);
   check(source,"source");obs_source_set_audio_mixers(source,0);obs_set_output_source(0,source);obs_source_release(source);
  }
  counter::feed.target(42);
  int ok=0,bad=0;
  for(int n=0;n<(argc>2?atoi(argv[2]):10);++n){
   Sleep(500);auto value=counter::feed.latest(42,GetTickCount64());if(value)++ok;
   if(argc>4&&value&&(value<atoi(argv[3])||value>atoi(argv[4])))bad++;
   std::cout<<value<<" "<<std::flush;
  }
  counter::feed.target(0);check(!counter::feed.latest(42,GetTickCount64()),"stale reading");
  cap.reader.enter();
  std::cout<<"format="<<cap.reader.format<<" lag="<<obs_get_lagged_frames()-cap.firstLag<<std::endl;
  cap.reader.leave();
  cap.stopBuffer();
  check(path.empty()?ok==0:ok>0,"unexpected FPS");
  check(!bad,"out-of-range reading on reference clip");
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
