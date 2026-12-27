// Replay a whole sequence of nested OBS snapshots against disposable copies.
// Usage: intervals.exe <empty absolute output dir> <input1.mp4> <input2.mp4> ...
#include "../src/studio.hpp"
int wmain(int argc,wchar_t**argv){
 try{
  api::load();
  check(argc>=4,"output directory and two or more nested inputs required");
  fs::path work=argv[1];check(work.is_absolute()&&fs::create_directory(work),"new folder required");
  interval::Boundary previous;
  int prev=0;
  auto same=stamp();
  for(int i=2;i<argc;++i){
   fs::path input=argv[i],tmp=work/L"Pending.mp4";
   check(input.is_absolute()&&fs::copy_file(input,tmp),"copy");
   int count;double seconds;
   {
    interval::Movie movie;movie.open(tmp);
    check(previous.locate(movie,movie.frames)==prev,"wrong cut");
    count=movie.frames;
    seconds=double(movie.video->duration-movie.at(prev).time)*movie.video->tb.n/movie.video->tb.d;
   }
   auto media=interval::finish(tmp,verifyMp4(tmp,2),previous,count,180);
   auto out=Capture::publishReplay(tmp,same);
   studio::Input editor;editor.open(out);
   check(media.audio==2&&std::abs(seconds-media.seconds)<.002&&std::abs(editor.duration-seconds)<.002,"bad duration");
   std::cout<<i-1<<" "<<count-prev<<" frames "<<media.seconds<<"s "<<path8(out)<<std::endl;
   prev=count;
  }
  check(int(std::distance(fs::directory_iterator(work),fs::directory_iterator{}))==argc-2,"overwritten");
  return 0;
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
