// Derive a short microphone-only test mix from a recording with track labels.
// No writes to the original folder. Destination must be a new absolute file.
#include "../src/studio.hpp"
int wmain(int argc,wchar_t**argv){
 try{
  api::load();check(argc==3,"source and output required");
  fs::path file=argv[1],out=argv[2];
  check(file.is_absolute()&&out.is_absolute()&&!fs::exists(out),"paths");
  studio::Plan plan;plan.source=file;plan.to=3;plan.monoVoice=true;plan.audio=2;
  studio::Feedback f;studio::render(plan,out,1,f);
  check(verifyMp4(out,1).seconds>2.9,"output");
  return 0;
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
