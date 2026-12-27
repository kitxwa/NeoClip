#include "../src/engine.hpp"
static P diagnosticAudio(fs::path dir,int channel,bool broadband=false,int activeSide=-1){
 auto file=dir/("test-source-"+std::to_string(channel)+".wav");
 std::ofstream out(file,std::ios::binary);
 auto write=[&](uint32_t val,int count=4){out.write(reinterpret_cast<char*>(&val),count);};
 const int size=broadband?192000:96000;
 out<<"RIFF";write(size+36);out<<"WAVEfmt ";write(16);write(1,2);write(broadband?2:1,2);write(48000);write(size);write(size/48000,2);write(16,2);out<<"data";write(size);
 unsigned random=2863+channel;
 for(int i=0;i<48000;i++){
  if(broadband){
   for(int ch=0;ch<2;ch++){random=1664525u*random+1013904223u;write(activeSide<0||activeSide==ch?int16_t(int(random>>18)-8192):0,2);}
   continue;
  }
  int amplitude=channel?2000:13000;int period=channel?48:96;
  write(int16_t(amplitude*std::sin(6.28318530718*(i%period)/period)),2);
 }
 out.close();
 Data d;d.str("local_file",path8(file));d.flag("is_local_file",true);d.flag("looping",true);
 auto a=obs_source_create_private("ffmpeg_source",channel?"Test B":"Test A",d.p);check(a,"test audio");
 return a;
}
int main(int argc,char**argv){
 try {
  debugLog=true;
  Core core;core.init();
  Config cfg;cfg.generated=true;cfg.mic=true;
  const string mode=argc>4?argv[4]:"mix";
  const string sound=argc>6?argv[6]:"";
  const bool broadband=sound=="noise"||sound=="left"||sound=="right"||sound=="stereo";
  cfg.micMono=sound!="stereo";if(argc>7&&string(argv[7])=="eco")cfg.preset=0;
  const int side=sound=="left"||sound=="stereo"?0:sound=="right"?1:-1;
  cfg.separate=argc>5&&string(argv[5])=="interval";cfg.mix=mode=="mix";cfg.mic=mode!="system";cfg.system=mode!="mic";
  cfg.fps=argc>1?atoi(argv[1]):60;cfg.bitrate=cfg.fps>=120?60:40;cfg.seconds=argc>3?std::clamp(atoi(argv[3]),4,180):4;
  if(!cfg.preset)cfg.bitrate/=2;
  cfg.folder=home()/L"../../../build/test";cfg.folder=cfg.folder.lexically_normal();
  auto displays=choices("monitor_capture","monitor_id");
  for(auto &d:displays)std::cerr<<utf(d.label)<<" "<<d.width<<"x"<<d.height<<"@"<<d.hz<<" primary "<<d.primary<<std::endl;
  int countTarget=argc>2?atoi(argv[2]):2;
  Capture cap;cap.beginChecked(cfg,true);if(cfg.system){cap.sys=diagnosticAudio(cfg.folder,0,broadband);cap.route(cap.sys,false,1);}
  if(cfg.mic){cap.mic=diagnosticAudio(cfg.folder,1,broadband,side);cap.route(cap.mic,true,1);}
  std::cerr<<cap.cfg.encoder<<" started\n";
  auto t=steady_clock::now();int count=0,saves=0;
  bool written=false;
  while(steady_clock::now()-t<seconds(cfg.seconds+4+countTarget)){
   auto elapsed=duration<double>(steady_clock::now()-t).count();
   Data color;color.num("color",0xff000000|((unsigned(count++)*16833u)&0xffffff));obs_source_update(cap.src,color.p);
   if(elapsed>1&&!written){cap.beginRecord(cfg);written=true;}
   if(elapsed>cfg.seconds+1.25+saves*1.01 && saves<countTarget&&!cap.saving){std::cerr<<"save "<<obs_output_get_total_frames(cap.buf)<<"\n";cap.save();}
   if(cap.poll()){
    std::cerr<<"audio="<<cap.latestInfo.audio<<" duration="<<cap.latestInfo.seconds<<" levels "<<cap.desktopLevel.value()<<" "<<cap.micLevel.value()<<"\n";
    check(!cfg.system||cap.desktopLevel.signal.load()>0,"silent test system");
    check(!cfg.mic||cap.micLevel.signal.load()>0,"silent test mic");
    ++saves;std::cout<<"OK "<<path8(cap.latest)<<"\n"<<std::flush;}
   if(elapsed>6.5&&cap.rec)cap.stopRecord();
   Sleep(2);
  }
  std::cerr<<"frames "<<obs_output_get_total_frames(cap.buf)<<" fps "<<obs_get_active_fps()<<" saves "<<saves<<" lag "<<obs_get_lagged_frames()-cap.firstLag<<std::endl;
  if(cap.recording())cap.stopRecord();cap.stopBuffer();return saves==countTarget?0:1;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 2;}
}
