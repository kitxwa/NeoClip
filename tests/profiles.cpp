#include "../src/app.cpp"
int main(int argc,char**argv){
 OleInitialize(nullptr);
 gd::GdiplusStartupInput input;ULONG_PTR token;gd::GdiplusStartup(&token,&input,nullptr);
 try{
  fs::path input;if(argc>1)input=fs::absolute(argv[1]);
  Core core;core.init();
  auto base=(home()/L"../../../build/test").lexically_normal();
  auto work=base/L"Profiles"/stamp();
  fs::create_directories(work);
  auto target=work/"Replay_fixture.mp4";
  if(argc>1)fs::copy_file(input,target);
  else for(auto&entry:fs::directory_iterator(base)){
   if(entry.path().extension()!=L".mp4"||!entry.path().filename().wstring().starts_with(L"Replay_"))continue;
   auto pic=inspectMp4(entry.path());if(pic.audio!=2||pic.seconds<2||pic.seconds>8)continue;
   fs::copy_file(entry.path(),target);break;
  }
  App a;a.testing=true;a.motion.allowed=false;a.s.ready=true;a.tab=FilesTab;
  auto shot=studio::preview(target);check(shot.pixels&&shot.audio==2,"no dual track input");
  a.c.folder=work;a.startEditor(shot);
  for(int n=0;n<6;++n){
   a.openSheet(ExportPrefs);a.applyOption(ExportPrefs,n);
   auto &p=a.plan;
   studio::Feedback f;
   auto result=studio::save(p,f);auto pic=studio::preview(result);
   check(pic.pixels&&pic.audio==(n?1:2),"track failure");
   check((p.shape==1?pic.width*16==pic.height*9:pic.width==shot.width&&pic.height==shot.height),"wrong shape");
   auto object=handoff::fileObject({result});check(bool(object),"no draggable data");
   FORMATETC type{CF_HDROP,nullptr,DVASPECT_CONTENT,-1,TYMED_HGLOBAL};
   STGMEDIUM data{};check(SUCCEEDED(object->GetData(&type,&data)),"CF_HDROP");
   wchar_t drop[32768]{};DragQueryFileW(HDROP(data.hGlobal),0,drop,32768);ReleaseStgMedium(&data);
   check(fs::equivalent(result,drop)&&bool(handoff::web(n))==(n!=0),"upload target");
   check(!p.limit||fs::file_size(result)<=p.limit*1000000ull,"over profile limit");
   check(std::abs(pic.duration-shot.duration)<.1,"duration");
   std::cout<<n<<" "<<pic.width<<"x"<<pic.height<<" "<<pic.duration<<"s tracks="<<pic.audio<<" bytes="<<fs::file_size(result)<<" "<<path8(result)<<std::endl;
  }
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
 gd::GdiplusShutdown(token);OleUninitialize();
}
