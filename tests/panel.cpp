#include "../src/app.cpp"
// Own synthetic window; no global hotkey or capture source is registered.
int main(){
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 OleInitialize(nullptr);
 gd::GdiplusStartupInput input;ULONG_PTR token;gd::GdiplusStartup(&token,&input,nullptr);
 try{
  App a;a.testing=true;a.s.ready=true;a.s.buffer=a.s.source=true;a.c.mic=true;
  a.motion.manual=a.qMotion.manual=true;
  for(auto& k:a.c.keys)k.bound=true;
  WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"NeoClipPanelPerf";
  cls.lpfnWndProc=[](HWND h,UINT m,WPARAM w,LPARAM l)->LRESULT{
   if(m==WM_NCCREATE){auto a=(App*)((CREATESTRUCT*)l)->lpCreateParams;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)a);a->h=h;}
   auto a=(App*)GetWindowLongPtrW(h,GWLP_USERDATA);
   if(a&&(m==WM_HOTKEY||m==WM_PAINT||m==WM_ERASEBKGND||m==instance::activate))return a->handle(m,w,l);
   return DefWindowProcW(h,m,w,l);
  };
  RegisterClassW(&cls);
  auto h=CreateWindowExW(WS_EX_NOACTIVATE,cls.lpszClassName,L"NeoClip panel test",WS_POPUP,200,130,W,H,nullptr,nullptr,cls.hInstance,&a);
  check(h,"no test window");a.warmQuick();
  a.testing=false;usePalette(6);
  for(int scale:{80,90,100,110,125,150})for(bool buffer:{false,true}){
   a.s.buffer=buffer;
   a.c.zoomUI=scale;a.sizeToScreen(96);RECT r;GetClientRect(h,&r);
   check(std::abs(r.right*double(H)/W-r.bottom)<1.2,"scale stretched");
   gd::Bitmap testFrame(r.right,r.bottom,PixelFormat32bppARGB);
   gd::Graphics g(&testFrame);a.paint(g,r.right,r.bottom);
   for(int id:{RecBtn,buffer?SaveBtn:SourceBtn,BufBtn,MicBtn}){
    auto b=std::find_if(a.targets.begin(),a.targets.end(),[&](auto &v){return v.id==id;});
    check(b!=a.targets.end()&&a.at(int(a.ox+(b->x+b->w*.5f)*a.scale),int(a.oy+(b->y+b->h*.5f)*a.scale))==id,"scale hit test "+std::to_string(id)+" at "+std::to_string(scale));
   }
  }
  a.c.zoomUI=100;a.sizeToScreen(96);a.testing=true;std::cout<<"Scale + hit targets OK"<<std::endl;
  ShowWindow(h,SW_SHOWNOACTIVATE);UpdateWindow(h);
  std::vector<double> times;
  for(int n=0;n<20;++n){
   a.hot=n%2?SaveBtn:0;a.redraw();UpdateWindow(h);
   unsigned renders=a.qPaints;
   double start=preciseMs();
   SendMessageW(h,WM_HOTKEY,15,0);
   times.push_back(preciseMs()-start);
   check(IsWindowVisible(a.quick)&&IsWindowVisible(h)&&a.quick!=GetForegroundWindow(),"visibility");
   for(int i=1;i<=12;++i){
    a.quickStart=start-i*16;SendMessageW(a.quick,WM_TIMER,2,0);UpdateWindow(a.quick);
   }
   auto &surface=a.qSurface;auto alpha=[&](int x,int y){return ((BYTE*)surface.bits)[(y*surface.w+x)*4+3];};
   check(!alpha(0,0)&&!alpha(0,surface.h-1)&&!alpha(surface.w-1,0)&&!alpha(surface.w-1,surface.h-1),"square corners");
   bool aa=false;for(int y=0;y<25;y++)for(int x=0;x<25;x++)if(alpha(x,y)>0&&alpha(x,y)<255)aa=true;
   check(aa&&alpha(65,65)>235,"no alpha gradient");
   check(a.qPaints<=renders+1,"rerendered quick rows for motion");
   SendMessageW(h,WM_HOTKEY,15,0);check(!IsWindowVisible(a.quick),"panel close");
  }
  std::sort(times.begin(),times.end());
  std::cout<<"Visible dashboard. Alt+Z handler incl. synchronous first paint, n=20 ms median="<<times[10]<<" p95="<<times[18]<<" max="<<times[19]<<" panel rasterizations="<<a.qPaints<<std::endl;
  DestroyWindow(a.quick);DestroyWindow(h);
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
 gd::GdiplusShutdown(token);OleUninitialize();
}
