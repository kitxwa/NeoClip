#include "../src/app.cpp"
#include <wincodec.h>
int main(){
 OleInitialize(nullptr);
 gd::GdiplusStartupInput input;ULONG_PTR token;gd::GdiplusStartup(&token,&input,nullptr);
 try{
  Core core;core.init();
  App a;a.testing=true;a.s.ready=true;a.c.loadPrefs();a.c.byWindow=false;a.refresh();a.motion.allowed=false;
  a.c.folder=(home()/L"../../../build/test").lexically_normal();
  auto build=a.c.folder.parent_path();
  for(auto&k:a.c.keys)k.bound=true;
  a.scan();
  for(int j=0;j<std::min(6,int(a.files.size()));j++){
   auto&clip=a.files[j];clip.pic=studio::preview(clip.file);clip.requested=true;
  }
  ComPtr<IWICImagingFactory> factory;ComPtr<IWICBitmap> bitmap;
  check(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(factory.GetAddressOf()))),"WIC");
  check(SUCCEEDED(factory->CreateBitmap(W,H,GUID_WICPixelFormat32bppBGR,WICBitmapCacheOnLoad,bitmap.GetAddressOf())),"WIC bitmap");
  gd::Bitmap bmp(1,1,PixelFormat32bppPARGB);gd::Graphics g(&bmp);
  for(int i=0;i<19;i++){
   a.closeSheet();a.tab=MainTab;
   if(i==1)a.openSheet(SourceBtn);
   if(i==2)a.openSheet(Quality);
   if(i==3)a.tab=FilesTab;
   if(i==4||i==5){
    a.tab=FilesTab;
    if(i==4){for(auto&item:a.files)if(item.bytes>100000&&item.bytes<1600000){
     auto shot=studio::preview(item.file);if(shot.width==1920&&shot.fps==120&&shot.pixels){a.startEditor(shot);break;}
    }if(a.editing.path.empty())a.startEditor(a.files.front().pic);}
    if(i==5)a.applyOption(ExportPrefs,2);
   }
   if(i==11){a.tab=PrefsTab;a.page=ReplayPage;}
   if(i==12){a.tab=FilesTab;a.openSheet(ExportPrefs);}
   if(i==13){a.tab=FilesTab;a.editing={};a.askDelete(a.files[0].file);}
   if(i==14){a.s.record=a.s.buffer=a.s.source=true;a.s.elapsed=256;}
   if(i==16||i==17){
    a.tab=PrefsTab;a.page=FpsPage;
    if(i==17){a.c.fpsHud=true;a.report.begin(0,60,0);
     for(int n=0;n<65;++n)a.report.add({n,n==35?44:60,n==51?103:191+n%13,n==35?6:0,84,252},1200);
    }
   }
   if(i==18){a.tab=FilesTab;a.startEditor(a.files.front().pic);a.applyOption(ExportPrefs,4);a.shareProfile=4;a.finishedCopy=a.editing.path;}
   if(i==15){a.tab=PrefsTab;a.page=AdvancedPage;}
   if(i==6||i==7){a.tab=PrefsTab;a.page=AudioPage;a.c.applications=i==7;}
   if(i==8){a.tab=PrefsTab;a.page=KeysPage;}
   if(i==9)a.openSheet(QuickBtn);
   if(i==10){a.tab=PrefsTab;a.page=VideoPage;}
   check(a.surface.start(nullptr,W,H,bitmap.Get()),"D2D init failed");auto save=g.Save();a.paint(g,W,H,&a.surface);g.Restore(save);check(a.surface.end(),"D2D paint failed");
   std::vector<BYTE> pixels(W*H*4);
   check(SUCCEEDED(bitmap->CopyPixels(nullptr,4*W,UINT(pixels.size()),pixels.data())),"readback");
   gd::Bitmap output(W,H,W*4,PixelFormat32bppRGB,pixels.data());
   CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
   output.Save((build/(L"look"+num(i)+L".png")).c_str(),&png,nullptr);
  }
  {
   gd::Bitmap sample(600,180,PixelFormat32bppARGB);
   {
    gd::Graphics device(&sample);device.Clear(gd::Color(0xff171825));
    for(int k=0;k<6;k++){
     auto restore=device.Save();device.TranslateTransform(3+200*(k%3),6+83*(k/3));Canvas canvas(device);
     performance::Hud::draw(canvas,a.report,k>=3,.6f,k%3);device.Restore(restore);
    }
   }
   CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
   sample.Save((build/L"fps084.png").c_str(),&png,nullptr);
  }
  a.surface.discard();
  HWND hidden=CreateWindowExW(WS_EX_NOACTIVATE,L"STATIC",L"",WS_POPUP,0,0,W,H,nullptr,nullptr,nullptr,nullptr);
  a.tab=MainTab;a.motion.allowed=true;a.s.source=a.s.buffer=true;
  std::vector<double> times;
  for(int i=0;i<40;i++){
   if(!i){a.openSheet(SourceBtn);a.testing=false;}
   if(i==20)a.closeSheet();
   check(a.surface.start(hidden,W,H),"overlay GPU init");
   auto k=g.Save();a.paint(g,W,H,&a.surface);g.Restore(k);check(a.surface.end(),"popover paint");Sleep(12);
  }
  check(!a.sheet&&!a.lastSheet,"transition did not finish");
  for(int i=0;i<220;i++){
   a.hot=i%50<25?RecBtn:SaveBtn;auto start=preciseMs();
   check(a.surface.start(hidden,W,H),"GPU init");auto k=g.Save();a.paint(g,W,H,&a.surface);g.Restore(k);check(a.surface.end(),"GPU paint");
   if(i>=20)times.push_back(preciseMs()-start);
  }
  std::sort(times.begin(),times.end());std::cout<<"Offscreen HWND CPU submit ms p50="<<times[100]<<" p95="<<times[190]<<" max="<<times.back()<<std::endl;
  DestroyWindow(hidden);
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
 gd::GdiplusShutdown(token);OleUninitialize();
}
