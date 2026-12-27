#include "language.hpp"
#pragma once
#include "engine.hpp"
#include <map>
#include <functional>
// libav 61 / libavutil 59 from the pinned runtime. The DLL owns each
// variable-size object. Only the public fields up to the last one used here.
namespace studio {
using namespace interval;
struct Params {
 int type,id;unsigned tag;uint8_t* extra;int extraSize;Opaque side;int sideCount,format;
 int64_t bitrate;int bits,rawBits,profile,level,width,height;Rate aspect,framerate;
 int fieldOrder,range,primaries,trc,space,chroma,delay;
 struct {int order,channels;uint64_t mask;Opaque opaque;} layout;
 int sampleRate;
};
struct Frame {
 uint8_t*plane[8];int pitch[8];uint8_t**extended;
 int width,height,samples,format,key,picture;Rate aspect;int64_t pts;
};
static_assert(offsetof(Frame,pts)==136&&offsetof(Params,width)==72&&offsetof(Params,sampleRate)==152);
struct Lib:Api{
 #define CODECS(X) \
 X(Opaque,avcodec_find_decoder,int) X(Opaque,avcodec_find_encoder_by_name,C) X(Opaque,avcodec_alloc_context3,Opaque) \
 X(void,avcodec_free_context,Opaque*) X(int,avcodec_open2,Opaque,Opaque,Opaque*) X(int,avcodec_parameters_to_context,Opaque,Opaque) \
 X(int,avcodec_parameters_from_context,Opaque,Opaque) X(int,avcodec_send_packet,Opaque,Packet*) X(int,avcodec_receive_frame,Opaque,Frame*) \
 X(int,avcodec_send_frame,Opaque,Frame*) X(int,avcodec_receive_packet,Opaque,Packet*) X(Params*,avcodec_parameters_alloc) X(void,avcodec_parameters_free,Params**)
 #define UTILS(X) \
 X(unsigned,avutil_version) X(Frame*,av_frame_alloc) X(void,av_frame_free,Frame**) X(int,av_frame_get_buffer,Frame*,int) \
 X(void,av_frame_unref,Frame*) X(int,av_frame_make_writable,Frame*) X(int,av_opt_set,Opaque,C,C,int) \
 X(int,av_dict_set,Opaque*,C,C,int) X(void,av_dict_free,Opaque*) X(int,av_strerror,int,char*,size_t)
 #define SCALE(X) \
 X(Opaque,sws_getCachedContext,Opaque,int,int,int,int,int,int,int,Opaque,Opaque,Opaque) X(void,sws_freeContext,Opaque) \
 X(int,sws_scale,Opaque,uint8_t*const*,const int*,int,int,uint8_t*const*,const int*)
 #define FIELD(r,n,...) r(*n)(__VA_ARGS__)=nullptr;
 CODECS(FIELD) UTILS(FIELD) SCALE(FIELD)
 #undef FIELD
 Lib(){
  #define RESOLVE(r,n,...) n=reinterpret_cast<decltype(n)>(GetProcAddress(mod,#n));check(n!=nullptr,#n);
  auto mod=GetModuleHandleW(L"avcodec-61.dll");CODECS(RESOLVE)
  mod=GetModuleHandleW(L"avutil-59.dll");UTILS(RESOLVE)
  mod=GetModuleHandleW(L"swscale-8.dll");SCALE(RESOLVE)
  #undef RESOLVE
  #undef CODECS
  #undef UTILS
  #undef SCALE
  check((avutil_version()>>16)==59,ncLang::pick("Версия библиотеки видео не поддерживается","Unsupported video library version"));
 }
};
inline Lib& lib(){static Lib a;return a;}
inline void ok(int code,const char*what){
 if(code>=0)return;
 char buf[192]{};lib().av_strerror(code,buf,sizeof(buf));
 throw std::runtime_error(string(what)+" ("+buf+")");
}
constexpr int eof=-541478725;
inline double secs(int64_t pts,Rate tb){return double(pts)*tb.n/tb.d;}
inline int64_t ticks(double s,Rate tb){return std::llround(s*tb.d/tb.n);}
#include "audioformat.inl"
struct Codec{
 Stream*audioStream=nullptr;
 std::unique_ptr<AudioFormat> normalize;
 Lib& a=lib();Opaque ctx=nullptr;
 Frame*f=a.av_frame_alloc();
 Codec(){check(f,ncLang::pick("Мало памяти","Low memory"));}
 Codec(const Codec&)=delete;
 ~Codec(){a.av_frame_free(&f);if(ctx)a.avcodec_free_context(&ctx);}
 void init(Opaque impl,Opaque params){
  check(impl,ncLang::pick("Кодек не поддерживается","Unsupported codec"));ctx=a.avcodec_alloc_context3(impl);check(ctx,ncLang::pick("Не удалось открыть кодек","Could not open codec"));
  ok(a.avcodec_parameters_to_context(ctx,params),ncLang::pick("Настройки потока","Stream settings"));
 }
 void option(C key,string value){ok(a.av_opt_set(ctx,key,value.c_str(),1),key);}
 void decoder(Stream*s,bool viewing=false){
  auto meta=(Params*)s->codec;if(meta->type==1)audioStream=s;
  auto impl=a.avcodec_find_decoder(((Params*)s->codec)->id);init(impl,s->codec);
  option("threads",audioStream?"1":viewing?std::to_string(std::clamp(std::thread::hardware_concurrency()/2,3u,8u)):"2");
  if(viewing&&!audioStream)option("skip_loop_filter","8"); // AVDISCARD_NONREF, preview only
  ok(a.avcodec_open2(ctx,impl,nullptr),ncLang::pick("Декодирование","Decoding"));
 }
 template<class Fn>void decode(Packet*packet,Fn feed){
  ok(a.avcodec_send_packet(ctx,packet),ncLang::pick("Ошибка чтения потока","Stream read error"));
  for(;;){
   auto r=a.avcodec_receive_frame(ctx,f);
   if(r==-11||r==eof){if(!packet&&normalize){normalize->feed(nullptr,feed);normalize.reset();}return;}
   ok(r,ncLang::pick("Ошибка чтения кадра","Frame read error"));
   if(audioStream&&!normalize){
    auto p=(Params*)audioStream->codec;
    if(p->sampleRate!=48000||p->layout.channels!=2||f->format!=8||f->samples!=1024){
     normalize=std::make_unique<AudioFormat>();normalize->start(audioStream,f->format);
    }
   }
   if(normalize)normalize->feed(f,feed);else feed(f);
   a.av_frame_unref(f);
  }
 }
};
struct Input {
 Lib&a=lib();Context*ic=nullptr;Packet*p=a.av_packet_alloc();
 Rate tb{};double duration=0;int width=0,height=0,fps=0,audio=0;
 // Avoid decoding a probe on each seek when the MP4 index, video header
 // and AAC-LC configuration already agree. Export still does a full probe.
 bool indexedPreview()const{
  auto v=ic->streams[0];auto info=(Params*)v->codec;
  if((info->id!=27&&info->id!=173)||!info->extra||info->extraSize<=0||
     v->duration<=0||info->width<=0||info->height<=0||a.avformat_index_get_entries_count(v)<3)return false;
  static constexpr int rates[]={96000,88200,64000,48000,44100,32000,24000,22050,16000,12000,11025,8000,7350};
  for(unsigned i=1;i<ic->count;++i){
   auto p=(Params*)ic->streams[i]->codec;
   if(p->id!=86018||!p->extra||p->extraSize<2||p->extra[0]>>3!=2)return false;
   int rate=((p->extra[0]&7)<<1)|(p->extra[1]>>7);
   if(rate>=int(std::size(rates))||rates[rate]!=p->sampleRate||
      ((p->extra[1]>>3)&15)!=p->layout.channels)return false;
  }
  return true;
 }
 void open(const fs::path&path,bool viewing=false){
  check(p,ncLang::pick("Мало памяти","Low memory"));
  ok(a.avformat_open_input(&ic,path8(path).c_str(),nullptr,nullptr),ncLang::pick("Не удалось открыть клип","Could not open clip"));
  check(ic->count>=2&&ic->count<=7,ncLang::pick("Выберите MP4 с видео и звуком AAC","Choose an MP4 with video and AAC audio"));
  if(!viewing||!indexedPreview())ok(a.avformat_find_stream_info(ic,nullptr),ncLang::pick("Ошибка чтения дорожек","Could not read tracks"));
  auto v=ic->streams[0];auto info=(Params*)v->codec;
  width=info->width;height=info->height;tb=v->tb;
  check(info->type==0&&width>0&&height>0&&width<=8192&&height<=8192&&tb.d>0&&tb.n>0,ncLang::pick("Неизвестный формат видео","Unknown video format"));
  duration=secs(v->duration,tb);
  check(duration>.01&&duration<864000,ncLang::pick("Клип ещё записывается или повреждён","Clip is still recording or damaged"));
  fps=int(std::lround((v->frames>0?v->frames:a.avformat_index_get_entries_count(v))/duration));
  if(a.avformat_index_get_entries_count(v)>2){
   auto delta=a.avformat_index_get_entry(v,2)->time-a.avformat_index_get_entry(v,1)->time;
   if(delta>0&&secs(delta,tb)>=1./240)fps=int(std::lround(1./secs(delta,tb)));
  }
  if(fps<10||fps>240)fps=info->framerate.d>0?std::clamp(info->framerate.n/info->framerate.d,10,240):60;
  audio=int(ic->count)-1;
  for(unsigned i=1;i<ic->count;i++){
   auto audioInfo=(Params*)ic->streams[i]->codec;
   check(audioInfo->type==1&&audioInfo->sampleRate>=8000&&audioInfo->sampleRate<=192000&&(audioInfo->layout.channels==1||audioInfo->layout.channels==2),ncLang::pick("Нужен звук моно или стерео","Mono or stereo audio required"));
  }
 }
 void seek(double pos){
  if(pos>.001)ok(a.av_seek_frame(ic,0,ticks(pos,tb),1),ncLang::pick("Ошибка перемотки","Seek error"));
 }
 ~Input(){if(p)a.av_packet_free(&p);if(ic)a.avformat_close_input(&ic);}
};
struct Scale {
 Opaque ctx{};
 ~Scale(){if(ctx)lib().sws_freeContext(ctx);}
 void convert(Frame*f,int w,int h,int format,uint8_t**planes,int*strides,int x=0,int y=0,int cropW=0,int cropH=0){
  uint8_t* data[8];std::copy_n(f->plane,8,data);
  if(!cropW){cropW=f->width;cropH=f->height;}
  if(x||y){
   check(f->format==0||f->format==12,ncLang::pick("Кадрирование доступно для видео 8 бит","Cropping requires 8-bit video"));
   for(int i=0;i<3;i++)data[i]+=(x>>int(i!=0))+(y>>int(i!=0))*f->pitch[i];
  }
  ctx=lib().sws_getCachedContext(ctx,cropW,cropH,f->format,w,h,format,2,nullptr,nullptr,nullptr);
  check(ctx,ncLang::pick("Не удалось изменить размер кадра","Could not resize frame"));
  check(lib().sws_scale(ctx,data,f->pitch,0,cropH,planes,strides)==h,ncLang::pick("Ошибка масштабирования","Scaling error"));
 }
};
// Fragmented recordings survive an interrupted muxer up to the last complete
// moof/mdat pair. Recovery is an explicit action and never writes to the input.
inline uint64_t recoverable(const fs::path&path){
 if(!path.filename().wstring().starts_with(L"Recording_"))return 0;
 std::ifstream f(path,std::ios::binary|std::ios::ate);if(!f||f.tellg()<64)return 0;
 uint64_t end=uint64_t(f.tellg()),pos=0,safeEnd=0;
 char tail[12]{};f.seekg(end-12);f.read(tail,12);if(!memcmp(tail,"mfro",4))return 0;
 bool moov=false,fragment=false;
 while(pos+8<=end&&f){
  uint8_t head[16]{};f.seekg(pos);if(!f.read((char*)head,8))break;
  uint64_t size=0;for(int j=0;j<4;++j)size=(size<<8)|head[j];
  if(size==1){
   if(!f.read((char*)head+8,8))break;
   size=0;for(int j=8;j<16;++j)size=(size<<8)|head[j];
  }
  if(size<8||size>end-pos)break;
  auto type=[&](const char*tag){return memcmp(head+4,tag,4)==0;};
  if(type("moov"))moov=true;
  else if(type("moof")&&moov)fragment=true;
  else if(type("mdat")&&fragment){safeEnd=pos+size;fragment=false;}
  else if(type("mfra"))return 0;
  pos+=size;
 }
 return safeEnd;
}
struct Shot {
 fs::path path;double second=0,duration=0;
 int w=0,h=0,width=0,height=0,fps=0,audio=0;
 std::shared_ptr<std::vector<unsigned char>> pixels;
 bool interrupted=false;wstring error;std::vector<wstring> names;
};
inline fs::path trackFile(const fs::path&path){return path.parent_path()/L".neoclip"/(path.stem().wstring()+L".tracks");}
inline void remember(const fs::path&path,const std::vector<string>&names){
 try{
  auto file=trackFile(path);bool created=fs::create_directories(file.parent_path());
  auto flags=GetFileAttributesW(file.parent_path().c_str());
  if(created&&flags!=INVALID_FILE_ATTRIBUTES)SetFileAttributesW(file.parent_path().c_str(),flags|FILE_ATTRIBUTE_HIDDEN);
  std::ofstream out(file,std::ios::binary);
  for(auto&n:names)out<<n<<'\n';
 }catch(...){}
}
inline Shot preview(const fs::path&path,double when=-1,int maxWidth=352,const std::atomic<unsigned>*generation=nullptr,unsigned request=0){
 Shot pic;pic.path=path;pic.second=when;
 try{
  if(when<0&&recoverable(path)>0){pic.interrupted=true;pic.error=ncLang::pick(L"Запись прервалась. Можно восстановить целые фрагменты.",L"Recording interrupted. Intact segments can be recovered.");return pic;}
  Input in;in.open(path,true);Codec decoder;decoder.decoder(in.ic->streams[0],maxWidth>=768);
  pic.duration=in.duration;pic.width=in.width;pic.height=in.height;pic.audio=in.audio;pic.fps=in.fps;
  std::ifstream names(trackFile(path),std::ios::binary);
  for(int i=0;i<in.audio;i++){
   string line;std::getline(names,line);
   wstring name=line=="Mix"?ncLang::pick(L"Общая",L"Mix"):line=="System"?ncLang::pick(L"Система",L"System"):line=="Microphone"?ncLang::pick(L"Микрофон",L"Microphone"):line=="Window"?ncLang::pick(L"Окно",L"Window"):line=="Silence"?ncLang::pick(L"Без звука",L"Silent"):wide(line);
   pic.names.push_back(name.empty()?ncLang::pick(L"Дорожка ",L"Track ")+std::to_wstring(i+1):name);
  }
  double pos=std::clamp(when<0?std::min(in.duration*.25,1.0):when,0.,std::max(0.,in.duration-.06));
  in.seek(pos);
  auto feed=[&](Frame*f){
   if(pic.pixels||secs(f->pts,in.tb)+.012<pos)return;
   float ratio=std::min(maxWidth/float(f->width),maxWidth*.75f/f->height);
   pic.w=std::max(2,int(f->width*ratio));pic.h=std::max(2,int(f->height*ratio));
   auto pixels=std::make_shared<std::vector<unsigned char>>(pic.w*pic.h*4+128);
   uint8_t*data[4]={pixels->data()};int stride[4]={pic.w*4};Scale scaler;
   scaler.convert(f,pic.w,pic.h,28,data,stride);pic.pixels=pixels;
  };
  for(int k=0;k<2500&&!pic.pixels&&in.a.av_read_frame(in.ic,in.p)>=0;k++){
   if(generation&&generation->load()!=request)return pic;
   if(!in.p->index)decoder.decode(in.p,feed);
   in.a.av_packet_unref(in.p);
  }
  if(!pic.pixels)decoder.decode(nullptr,feed);
  check(bool(pic.pixels),ncLang::pick("Кадр недоступен","Frame unavailable"));
 }catch(const std::exception&e){pic.error=wide(e.what());}
 return pic;
}
// Choose a stable crop from local contrast in a representative frame.
// A fixed crop keeps the HUD steady even when the camera turns quickly.
inline double framing(const Shot&pic){
 if(!pic.pixels||pic.w<16||pic.h<16)return .5;
 const bool horizontal=pic.w*16>pic.h*9;
 int span=horizontal?pic.w:pic.h;
 int crop=std::min(span,horizontal?pic.h*9/16:pic.w*16/9);
 if(crop<3||span-crop<4)return .5;
 std::vector<double> weight(span,0);
 auto luma=[&](int x,int y){auto px=pic.pixels->data()+4*(y*pic.w+x);return (2*px[2]+5*px[1]+px[0])/8;};
 for(int y=2;y<pic.h-2;y+=2)for(int x=2;x<pic.w-2;x+=2){
  auto detail=std::abs(luma(x+2,y)-luma(x-2,y))+std::abs(luma(x,y+2)-luma(x,y-2));
  double center=1-std::abs((horizontal?double(y)/pic.h:double(x)/pic.w)-.5);
  weight[horizontal?x:y]+=std::min(detail,120)*center;
 }
 for(int j=1;j<span;j++)weight[j]+=weight[j-1];
 double best=0,result=.5;
 for(int start=0;start+crop<=span;start++){
  double pos=double(start)/(span-crop);
  auto score=(weight[start+crop-1]-(start?weight[start-1]:0))*(1-.38*std::abs(pos-.5));
  if(score>best){best=score;result=pos;}
 }
 return result;
}
struct Plan {
 fs::path source;
 double from=0,to=0,position=.5;
 int limit=0,shape=0; // 0 original, 1 portrait crop, 2 portrait fit
 unsigned audio=0; // zero keeps the original tracks, otherwise selects a mix
 int profile=0;bool recovery=false,monoVoice=false;
 int master=100;
 std::array<int,6> levels{100,100,100,100,100,100};
 fs::path directory;
};
struct Output {
 Lib&a=lib();Context*oc=nullptr;
 Packet*p=a.av_packet_alloc();
 ~Output(){
  if(oc){if(oc->io)a.avio_closep(&oc->io);a.avformat_free_context(oc);}
  if(p)a.av_packet_free(&p);
 }
 void open(const fs::path&path){
  check(p,ncLang::pick("Мало памяти","Low memory"));ok(a.avformat_alloc_output_context2(&oc,nullptr,"mp4",path8(path).c_str()),ncLang::pick("Создание копии","Creating copy"));
 }
 Stream* add(Rate tb){
  auto stream=a.avformat_new_stream(oc,nullptr);check(stream,ncLang::pick("Ошибка добавления дорожки","Could not add track"));
  stream->tb=tb;return stream;
 }
 void begin(const fs::path&path){
  ok(a.avio_open(&oc->io,path8(path).c_str(),2),ncLang::pick("Открытие файла","Opening file"));
  ok(a.avformat_write_header(oc,nullptr),ncLang::pick("Запись заголовка","Writing header"));
 }
 void end(){
  ok(a.av_write_trailer(oc),ncLang::pick("Ошибка записи MP4","MP4 write error"));ok(a.avio_closep(&oc->io),ncLang::pick("Закрытие MP4","Closing MP4"));
 }
 void encode(Codec&codec,Frame*f,int idx,Rate tb){
  ok(a.avcodec_send_frame(codec.ctx,f),ncLang::pick("Ошибка кодирования","Encoding error"));
  for(;;){
   auto r=a.avcodec_receive_packet(codec.ctx,p);
   if(r==-11||r==eof)return;
   ok(r,ncLang::pick("Ошибка кодирования кадра","Frame encoding error"));p->index=idx;
   if(!p->duration)p->duration=idx?1024:1;
   a.av_packet_rescale_ts(p,tb,oc->streams[idx]->tb);
   ok(a.av_interleaved_write_frame(oc,p),ncLang::pick("Ошибка записи копии","Could not write copy"));
  }
 }
};
struct Parameters {
 Params*p=lib().avcodec_parameters_alloc();
 Parameters(){check(p,ncLang::pick("Нет памяти для кодека","Low memory for codec"));}
 ~Parameters(){lib().avcodec_parameters_free(&p);}
};

// Mix only user-selected stereo stems. Keep a bounded, timestamped buffer so
// a missing AAC packet on one track never shifts the other tracks.
struct AudioMix {
 static constexpr Rate tb{1,48000};
 Codec enc;std::array<std::unique_ptr<Codec>,7> readers;
 struct Block {float samples[2][1024]{};};
 std::map<int64_t,Block> pending;
 int64_t cursor=0,total=0;
 int voice=-1;
 int count=0;Frame*model=nullptr;bool seen=false;
 std::function<void(const Block&,int)> monitor;
 void start(Input&in,Output&out,const Plan&plan,int kbps){
  Parameters par;auto p=par.p;
  if(plan.monoVoice){
   std::ifstream names(trackFile(plan.source),std::ios::binary);
   string line;
   for(int j=1;j<=in.audio&&std::getline(names,line);j++)if(line=="Microphone")voice=j;
  }
  for(int j=1;j<=in.audio;j++)if(plan.audio&(1u<<(j-1))){
   readers[j]=std::make_unique<Codec>();readers[j]->decoder(in.ic->streams[j]);count++;
  }
  check(count>0,ncLang::pick("Выберите хотя бы одну дорожку","Select at least one track"));
  if(!plan.monoVoice)voice=-1;
  total=ticks(plan.to-plan.from,tb);
  if(monitor)return;
  p->type=1;p->id=86018;p->format=8;p->sampleRate=48000;p->layout={1,2,3,nullptr};p->bitrate=kbps*1000;
  auto impl=lib().avcodec_find_encoder_by_name("aac");enc.init(impl,p);
  enc.option("time_base","1/48000");enc.option("flags","+global_header");
  ok(lib().avcodec_open2(enc.ctx,impl,nullptr),ncLang::pick("Кодировщик звука","Audio encoder"));
  ok(lib().avcodec_parameters_from_context(out.add(tb)->codec,enc.ctx),ncLang::pick("Дорожка AAC","AAC track"));
  total=ticks(plan.to-plan.from,tb);
 }
 void flush(Output&out,int64_t until){
  if(!model)return;
  while(cursor<until&&cursor<total){
   auto &b=pending[cursor/1024];
   if(monitor){monitor(b,int(std::min<int64_t>(1024,total-cursor)));pending.erase(cursor/1024);cursor+=1024;continue;}
   ok(lib().av_frame_make_writable(model),ncLang::pick("Аудиобуфер","Audio buffer"));
   model->pts=cursor;model->samples=int(std::min<int64_t>(1024,total-cursor));
   for(int ch=0;ch<2;ch++)for(int k=0;k<model->samples;k++)
    reinterpret_cast<float*>(model->plane[ch])[k]=std::clamp(b.samples[ch][k],-.999f,.999f);
   out.encode(enc,model,1,tb);pending.erase(cursor/1024);cursor+=1024;
  }
 }
 void packet(Input&in,Output&out,const Plan&plan,Packet*p){
  int idx=p->index;decodeTrack(in,out,plan,p,idx);
 }
 void drain(Input&in,Output&out,const Plan&plan){
  for(int i=1;i<=in.audio;i++)if(readers[i]&&readers[i]->normalize)decodeTrack(in,out,plan,nullptr,i);
 }
 void decodeTrack(Input&in,Output&out,const Plan&plan,Packet*p,int idx){
  if(!readers[idx])return;
  auto base=in.ic->streams[idx]->tb;
  readers[idx]->decode(p,[&](Frame*f){
   check(f->format==8&&f->samples<=1024&&f->plane[1],ncLang::pick("Требуется стерео AAC","Stereo AAC required"));
   int64_t first=ticks(secs(f->pts,base)-plan.from,tb);
   if(first>=total||first+f->samples<=0)return;
   if(!model){
    model=enc.f; // allocate a writable frame using the decoder's stereo layout
    auto &a=lib();auto mod=GetModuleHandleW(L"avutil-59.dll");
    auto ref=reinterpret_cast<int(*)(Frame*,const Frame*)>(GetProcAddress(mod,"av_frame_ref"));
    check(ref&&f->samples==1024,ncLang::pick("Не удалось открыть аудиобуфер","Could not open audio buffer"));ok(ref(model,f),ncLang::pick("Копирование звука","Copying audio"));
   }
   seen=true;flush(out,first-(monitor?4096:48000));
   auto *l=reinterpret_cast<float*>(f->plane[0]),*r=reinterpret_cast<float*>(f->plane[1]);
   double gain=(count==1?1.:1./std::sqrt(double(count)))*plan.levels[idx-1]*.01*plan.master*.01;
   for(int k=0;k<f->samples;k++){
    auto t=first+k;if(t<cursor||t>=total)continue;
    auto&b=pending[t/1024];
    float left=l[k],right=r[k];
    if(idx==voice)left=right=(left+right)*.5f;
    b.samples[0][t%1024]+=float(gain*left);
    b.samples[1][t%1024]+=float(gain*right);
   }
  });
 }
 void finish(Output&out){check(seen,ncLang::pick("Нет звука в выбранном отрезке","No audio in selection"));flush(out,total);out.encode(enc,nullptr,1,tb);}
};
inline int even(double v){return std::max(2,2*int(v*.5+.5));}
struct Video {
 Codec decoder,enc;Scale scale;
 Rate tb{};int w=0,h=0,sw=0,sh=0,dx=0,dy=0,cw=0,ch=0,cx=0,cy=0;
 int64_t last=-1;
 void start(Input&in,Output&out,const Plan&plan,int kbps){
  auto& a=lib();decoder.decoder(in.ic->streams[0]);
  int maxEdge=kbps<550?480:kbps<1300?720:kbps<3200?1280:1920;
  int fps=std::min(in.fps,kbps<1800?30:60);tb={1,fps};
  cw=in.width;ch=in.height;
  double ratio=std::min(1.,double(maxEdge)/std::max(cw,ch));
  w=even(cw*ratio);h=even(ch*ratio);
  if(plan.shape){
   h=maxEdge;w=even(h*9./16);
   if(plan.shape==1){
    if(cw*16>ch*9){cw=std::min(cw,even(ch*9./16));cx=int((in.width-cw)*plan.position)&~1;}
    else{ch=std::min(ch,even(cw*16./9));cy=int((in.height-ch)*plan.position)&~1;}
   }
  }
  sw=w;sh=h;
  if(plan.shape==2){
   double scaleFactor=std::min(double(w)/cw,double(h)/ch);
   sw=even(cw*scaleFactor);sh=even(ch*scaleFactor);
   dx=((w-sw)/2)&~1;dy=((h-sh)/2)&~1;
  }
  Parameters par;auto p=par.p;p->type=0;p->id=27;p->format=0;p->width=w;p->height=h;p->bitrate=kbps*1000;
  p->aspect={1,1};p->framerate={fps,1};p->range=1;p->space=p->primaries=p->trc=1;
  auto impl=a.avcodec_find_encoder_by_name("libx264");enc.init(impl,p);
  enc.option("time_base","1/"+std::to_string(fps));enc.option("threads","3");enc.option("preset","veryfast");
  enc.option("flags","+global_header");enc.option("g",std::to_string(2*fps));enc.option("bf","0");
  enc.option("maxrate",std::to_string(kbps*1000));enc.option("bufsize",std::to_string(kbps*1300));
  ok(a.avcodec_open2(enc.ctx,impl,nullptr),ncLang::pick("Кодировщик H.264","H.264 encoder"));
  ok(a.avcodec_parameters_from_context(out.add(tb)->codec,enc.ctx),ncLang::pick("Дорожка видео","Video track"));
  auto f=enc.f;f->width=w;f->height=h;f->format=0;ok(a.av_frame_get_buffer(f,32),ncLang::pick("Видеобуфер","Video buffer"));
 }
 void process(Frame*frame,double time,Output&out){
  auto i=ticks(time,tb);if(i<=last||time<-.00001)return;
  auto f=enc.f;ok(lib().av_frame_make_writable(f),ncLang::pick("Память видеокадра","Video frame memory"));
  uint8_t* dst[4]{};
  for(int j=0;j<3;j++){
   int s=int(j!=0);
   if(dx||dy||sw<w||sh<h)memset(f->plane[j],j?128:16,f->pitch[j]*(h>>s));
   dst[j]=f->plane[j]+(dx>>s)+(dy>>s)*f->pitch[j];
  }
  scale.convert(frame,sw,sh,0,dst,f->pitch,cx,cy,cw,ch);
  f->pts=last=i;out.encode(enc,f,0,tb);
 }
};
struct Feedback{std::atomic<int> progress{0};std::atomic<bool> cancel{false};};
inline void render(Plan plan,const fs::path&path,double factor,Feedback& feedback){
 Input in;in.open(plan.source);Output out;out.open(path);
 plan.to=std::min(plan.to,in.duration);auto len=plan.to-plan.from;
 check(plan.from>=0&&len>=.1&&plan.position>=0&&plan.position<=1,ncLang::pick("Проверьте границы клипа","Check clip boundaries"));
 // An arbitrary start may be between keyframes. Copying that GOP could expose earlier footage.
 bool convert=plan.limit||plan.shape||plan.profile||plan.from>.00001||plan.to<in.duration-.00001;
 int budget=plan.limit?int(plan.limit*8000*.935*factor/len):plan.profile==2?16000:plan.profile==4?10000:12000;
 int sound=plan.audio?(budget<1200?96:budget<2400?160:320):320*in.audio;
 check(!plan.limit||budget>sound+165,ncLang::pick("Сократите отрезок или увеличьте размер файла","Shorten selection or increase file size"));
 Video video;AudioMix mix;
 if(convert)video.start(in,out,plan,std::min(24000,budget-sound));
 auto&a=in.a;
 for(unsigned i=convert?1:0;i<in.ic->count;i++){
  if(i&&plan.audio)break;
  auto src=in.ic->streams[i],dst=out.add(src->tb);dst->disposition=src->disposition;
  ok(a.avcodec_parameters_copy(dst->codec,src->codec),ncLang::pick("Копирование дорожек","Copying tracks"));
 }
 if(plan.audio)mix.start(in,out,plan,sound);
 out.begin(path);in.seek(plan.from);
 int result=0;
 int64_t videoCount=0;
 auto decoded=[&](Frame*frame){
  check(frame->width==in.width&&frame->height==in.height,ncLang::pick("Изменилось разрешение записи","Recording resolution changed"));
  auto time=secs(frame->pts,in.tb);
  if(time<plan.to-.00001)video.process(frame,time-plan.from,out);
 };
 bool tail=false;
 while((result=a.av_read_frame(in.ic,in.p))>=0){
  check(!feedback.cancel,ncLang::pick("Экспорт отменён","Export canceled"));
  auto p=in.p;int id=p->index;check(unsigned(id)<in.ic->count,ncLang::pick("Ошибка индекса","Index error"));
  auto tb=in.ic->streams[id]->tb;
  double time=secs(p->pts,tb);
  if(!id&&time>plan.to+.35){tail=true;break;}
  if(!id)feedback.progress=std::clamp(int(98*(time-plan.from)/len),0,98);
  if(!id&&convert){video.decoder.decode(p,decoded);}
  else if(id&&plan.audio){mix.packet(in,out,plan,p);}
  else if(time<plan.to&&(!id||time+secs(p->duration,tb)>plan.from)){
   auto off=ticks(plan.from,tb);p->pts-=off;p->dts-=off;p->pos=-1;
   if(!id)videoCount++;
   a.av_packet_rescale_ts(p,tb,out.oc->streams[id]->tb);
   ok(a.av_interleaved_write_frame(out.oc,p),ncLang::pick("Ошибка записи потока","Stream write error"));
  }
  a.av_packet_unref(p);
 }
 check(tail||result==eof,ncLang::pick("Ошибка чтения файла","File read error"));
 if(convert){video.decoder.decode(nullptr,decoded);check(video.last>=0,ncLang::pick("Нет кадров в отрезке","No frames in selection"));out.encode(video.enc,nullptr,0,video.tb);}
 else check(videoCount>0,ncLang::pick("Нет видео в отрезке","No video in selection"));
 if(plan.audio){mix.drain(in,out,plan);mix.finish(out);}
 out.end();
}
inline fs::path save(Plan plan,Feedback&feedback){
 check(fs::is_regular_file(plan.source),ncLang::pick("Исходный клип недоступен","Original clip unavailable"));
 auto dir=plan.directory.empty()?plan.source.parent_path():plan.directory;
 fs::create_directories(dir);
 auto name=dir/("Clip_"+stamp()+".mp4");
 fs::path tmp=name.wstring()+L".part";
 HANDLE file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 check(file!=INVALID_HANDLE_VALUE,ncLang::pick("Не удалось создать файл экспорта","Could not create export file"));CloseHandle(file);
 try{
  if(plan.recovery){
   auto length=recoverable(plan.source);check(length>0,ncLang::pick("Нет целых фрагментов для восстановления","No intact segments to recover"));
   std::ifstream in(plan.source,std::ios::binary);
   std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
   std::vector<char> buf(1024*1024);
   for(uint64_t copied=0;copied<length;){
    check(!feedback.cancel,ncLang::pick("Восстановление отменено","Recovery canceled"));
    auto n=std::min<uint64_t>(length-copied,buf.size());
    check(bool(in.read(buf.data(),n))&&bool(out.write(buf.data(),n)),ncLang::pick("Ошибка копирования фрагмента","Could not copy segment"));
    copied+=n;feedback.progress=int(98.*copied/length);
   }
   out.close();check(bool(out),ncLang::pick("Ошибка записи копии","Could not write copy"));
   {Input recovered;recovered.open(tmp);check(recovered.duration>0,ncLang::pick("Не удалось проверить восстановленное видео","Could not verify recovered video"));}
   verifyMp4(tmp,inspectMp4(plan.source).audio);
   check(MoveFileExW(tmp.c_str(),name.c_str(),MOVEFILE_WRITE_THROUGH),ncLang::pick("Ошибка сохранения восстановленной копии","Could not save recovered copy"));
   return name;
  }
  double factor=1;
  for(int pass=0;pass<3;pass++){
   render(plan,tmp,factor,feedback);
   auto size=fs::file_size(tmp);
   if(!plan.limit||size<=uint64_t(plan.limit)*1000000)break;
   check(pass<2,ncLang::pick("Не получилось уложиться в лимит. Выберите более короткий отрезок","File too large. Select a shorter range."));
   factor*=.91*plan.limit*1000000./size;
  }
  check(!feedback.cancel,ncLang::pick("Экспорт отменён","Export canceled"));
  auto source=inspectMp4(plan.source);
  auto info=verifyMp4(tmp,plan.audio?1:source.audio);
  check(std::abs(info.seconds-(plan.to-plan.from))<.23,ncLang::pick("Ошибка проверки длины копии","Could not verify copy length"));
  check(MoveFileExW(tmp.c_str(),name.c_str(),MOVEFILE_WRITE_THROUGH),ncLang::pick("Не удалось завершить экспорт","Could not finish export"));
  if(!plan.audio&&fs::is_regular_file(trackFile(plan.source))){
   std::error_code ec;fs::copy_file(trackFile(plan.source),trackFile(name),ec);
  }
  feedback.progress=100;return name;
 }catch(...){DeleteFileW(tmp.c_str());throw;}
}
}
