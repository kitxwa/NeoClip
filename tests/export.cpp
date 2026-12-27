#include "../src/studio.hpp"
int main(int argc,char**argv){
 try{
  Core core;core.init();
  auto dir=(home()/L"../../../build/test").lexically_normal();
  auto file=argc>1?fs::absolute(argv[1]):fs::path();
  if(file.empty())for(auto&item:fs::directory_iterator(dir)){
   auto info=inspectMp4(item.path());if(item.path().extension()==L".mp4"&&info.audio==2&&info.seconds>3.5){file=item.path();break;}
  }
  std::cout<<path8(file)<<std::endl;
  auto shot=studio::preview(file);check(bool(shot.pixels),utf(shot.error));
  std::cout<<shot.width<<" x "<<shot.height<<" fps "<<shot.fps<<" duration "<<shot.duration<<" tracks "<<shot.audio<<std::endl;
  studio::Feedback f;
  for(int mode=0;mode<5;mode++){
   studio::Plan p;p.source=file;p.from=.54;p.to=std::min(3.21,shot.duration-.05);p.limit=mode?10:0;p.shape=mode==2?1:mode==3?2:0;
   p.audio=mode==1?1:mode>1?((1<<shot.audio)-1):0;if(mode==4)p.limit=1;
   auto name=studio::save(p,f);auto result=studio::preview(name);
   check(bool(result.pixels),utf(result.error));
   if(p.limit)check(fs::file_size(name)<=p.limit*1000000,"file too large");
   check((p.shape==0||result.height>result.width)&&std::abs(result.duration-(p.to-p.from))<.2,"wrong video");
   std::cout<<mode<<" "<<result.width<<" x "<<result.height<<" "<<result.duration<<" "<<path8(name)<<std::endl;
  }
  studio::Plan p;p.source=file;p.from=.5;p.to=1.;f.cancel=true;
  bool cancel=false;try{studio::save(p,f);}catch(...){cancel=true;}check(cancel,"cancel failed");
  for(auto&entry:fs::directory_iterator(dir)){
   auto src=entry.path();if(!src.filename().wstring().starts_with(L"Recording_")||entry.file_size()<1000000||entry.file_size()>90000000)continue;
   auto dest=dir/L"recovery"/("Recording_"+stamp()+".mp4");
   fs::create_directories(dest.parent_path());fs::copy_file(src,dest);
   auto length=fs::file_size(dest)*8/10;fs::resize_file(dest,length);
   studio::Plan repair;repair.source=dest;repair.recovery=true;f.cancel=false;
   auto bytes=studio::recoverable(dest);if(!bytes)continue;
   auto output=studio::save(repair,f);
   check(fs::file_size(output)==bytes&&fs::file_size(dest)==length&&studio::preview(output).duration>0,"recovery");
   std::cout<<"Salvage OK "<<path8(output)<<std::endl;break;
  }
  std::cout<<"Export OK"<<std::endl;
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
