#define NEOCLIP_TEST_SOURCE_LOSS
#include "../src/worker.hpp"
int main(){
 HWND h=CreateWindowW(L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
 try{
  Worker w;w.open(h);
  Config c;c.generated=true;c.seconds=5;c.method=1;
  c.folder=(home()/L"../../../build/test").lexically_normal();
  auto until=[&](auto condition){
   for(int i=0;i<350;i++){
    MSG msg;
    while(PeekMessage(&msg,h,RESULT,RESULT,PM_REMOVE)){
     std::unique_ptr<Notice> note((Notice*)msg.lParam);std::cout<<utf(note->message)<<std::endl;
    }
    auto s=w.snapshot();
    if(!s.busy&&condition(s))return;Sleep(50);
   }
   throw std::runtime_error("Worker timeout");
  };
  until([](State s){return s.ready;});
  w.send(ToggleBuffer,c);until([](State s){return s.buffer&&s.source&&s.age>1;});
  simulateLoss=true;
  until([](State s){return s.buffer&&s.waiting&&!s.source;});
  simulateLoss=false;
  until([](State s){return s.buffer&&!s.waiting&&s.source&&s.age>1;});
  w.send(SaveClip,c);until([](State s){return s.buffer&&!s.last.empty();});
  simulateLoss=true;
  until([](State s){return s.buffer&&s.waiting;});
  w.send(ToggleBuffer,c);until([](State s){return !s.buffer&&!s.waiting;});
  simulateLoss=false;Sleep(4000);
  check(!w.snapshot().buffer,"manual stop ignored");
  w.send(CloseApp,c);std::cout<<"Recovery OK"<<std::endl;
 }catch(const std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
 DestroyWindow(h);
}
