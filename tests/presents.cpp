#include "../src/presents.hpp"
int main(){
 performance::Presents p;
 LARGE_INTEGER now;QueryPerformanceCounter(&now);
 for(int i=0;i<=120;i++)p.push(8,now.QuadPart-p.hz.QuadPart+i*p.hz.QuadPart/120);
 check(p.rate()==120,"frame timestamps");
 p.start(GetCurrentProcessId());
 printf("Self only: DXGI session=%d Windows status=%lu\n",bool(p.session),p.error);
 p.stop();
 performance::Monitor monitor;
 auto self=GetCurrentProcessId();
 monitor.select(self);
 for(int i=0;i<100&&monitor.running!=self;++i)Sleep(10);
 check(monitor.running==self,"asynchronous telemetry startup");
 bool optical=false;
 auto nowMs=GetTickCount64();
 check(!monitor.rate(self,nowMs,optical)&&!optical,"no fabricated samples");
 // Simulate foreground recognition and an optical reading, including
 // a stale PID and a PID switch during capture.
 monitor.cs2=true;
 check(!monitor.rate(self,nowMs,optical),"no initial reading");
 counter::feed.at=nowMs;
 counter::feed.result=(counter::feed.request.load()&0xffffffff00000000ull)|uint32_t(299);
 check(monitor.rate(self,nowMs+300,optical)==299&&optical,"fallback");
 check(!monitor.rate(self+1,nowMs+300,optical),"wrong process");
 monitor.select(0);
 check(!monitor.rate(self,nowMs+300,optical),"focus switch");
 puts("Telemetry routing, no fallback on different PID and stop OK");
}
