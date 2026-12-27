#include "../src/engine.hpp"

namespace {
 int calls=0,failures=0;
 void report(S fmt,...){
  va_list args;
  va_start(args,fmt);logger(200,fmt,args,nullptr);va_end(args);
 }
 bool fakeInit(P){
  ++calls;
  if(failures<0){report("NVENC not supported");return false;}
  if(calls>failures)return true;
  report("[NVENC] %s","NVENC test subprocess crashed");
  return false;
 }
}
int main(){
 api::obs_init_module=fakeInit;
 for(int n:{0,1,2,3,-1}){
  calls=0;failures=n;
  bool ok=initNvenc(nullptr);
  if(ok!=(n>=0&&n<3)||calls!=std::clamp(n+1,1,3)||probingNvenc)return 2;
 }
 std::cout<<"NVENC probe: success, transient failure, capped retries, unsupported GPU OK\n";
 return 0;
}
