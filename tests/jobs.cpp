#include "../src/worker.hpp"
int main(){
 HWND h=CreateWindowW(L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
 try{
  Worker w;w.open(h);
  Config c;c.generated=true;c.seconds=4;c.fps=60;c.mic=true;
  c.folder=(home()/L"../../../build/test").lexically_normal();
  int reports=0;
  auto until=[&](auto predicate){
   for(int i=0;i<220;i++){
    MSG msg;
    while(PeekMessage(&msg,h,RESULT,RESULT,PM_REMOVE)){
     std::unique_ptr<Notice> note((Notice*)msg.lParam);std::cout<<utf(note->message)<<std::endl;
     check(!note->problem,"Worker error");
     if(note->replay.ready()){check(note->replay.audio==2,"track count");reports++;}
    }
    auto state=w.snapshot();if(!state.busy&&predicate(state))return;
    Sleep(50);
   }
   throw std::runtime_error("Worker timeout");
  };
  until([](State s){return s.ready;});
  w.send(ToggleRecording,c);until([](State s){return s.record&&s.source;});
  w.send(ToggleBuffer,c);until([](State s){return s.buffer&&s.age==4&&s.uptime>6;});
  c.micGain=85;w.send(SetGain,c);c.micGain=95;w.send(SetGain,c);
  w.send(SaveClip,c);until([](State s){return !s.last.empty()&&s.record&&s.buffer;});
  const auto initial=w.snapshot();
  until([&](State s){return s.uptime>initial.uptime+1.15;});
  w.send(SaveClip,c);until([&](State s){return !s.saving&&s.last!=initial.last&&s.buffer&&s.record&&s.age==4;});
  until([&](State s){return reports==2&&s.audioCount==2;});
  w.send(ToggleBuffer,c);until([](State s){return s.record&&!s.buffer;});
  w.send(ToggleRecording,c);until([](State s){return !s.record&&!s.buffer;});
  w.send(ToggleBuffer,c);until([](State s){return s.buffer&&s.age>1;});
  w.send(CloseApp,c);std::cout<<"Jobs OK"<<std::endl;
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
 DestroyWindow(h);
}
