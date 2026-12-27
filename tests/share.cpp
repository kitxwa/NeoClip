#include "../src/studio.hpp"
int main(int argc,char**argv){
 try{
  Core core;core.init();
  auto file=(home()/L"../../../build/test/MotionTest.mp4").lexically_normal();
  auto shot=studio::preview(file);check(shot.duration>24&&shot.audio==2,"need motion input");
  studio::Feedback f;
  for(int n:{10,25,50,100}){
   studio::Plan plan;plan.source=file;plan.from=1.62;plan.to=24.76;plan.limit=n;
   plan.audio=n==50?1:3;plan.shape=n==25?1:n==100?2:0;plan.position=studio::framing(shot);
   auto out=studio::save(plan,f);auto pic=studio::preview(out);
   check(pic.pixels&&pic.audio==1&&std::abs(pic.duration-23.14)<.1,"output metadata");
   check(fs::file_size(out)<=n*1000000,"file over limit");
   std::cout<<"SHARE "<<n<<" "<<fs::file_size(out)<<" "<<pic.duration<<" "<<pic.width<<"x"<<pic.height<<" "<<path8(out)<<std::endl;
  }
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
