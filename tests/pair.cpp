// Check a nested pair of complete rolling replays. Original files are read-only.
#include "../src/interval.hpp"
int wmain(int argc,wchar_t**argv){
 if(argc!=4)return 2;
 try{
  api::load();
  fs::path first=argv[1],second=argv[2],tmp=argv[3];
  check(first.is_absolute()&&second.is_absolute()&&tmp.is_absolute(),"absolute paths required");
  interval::Boundary previous;
  int frames=0;
  {
   interval::Movie a;a.open(first);
   frames=a.frames;previous.read(a,a.frames);
  }
  interval::Movie b;b.open(second);
  check(previous.locate(b,b.frames)==frames,"frame boundary mismatch");
  check(fs::copy_file(second,tmp,fs::copy_options::none),"copy failed");
  auto media=interval::finish(tmp,inspectMp4(second),previous,b.frames);
  std::cout<<"First "<<frames<<" total "<<b.frames<<" tail "<<b.frames-frames<<" visible seconds "<<media.seconds<<" audio "<<media.audio<<"\n";
  return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
