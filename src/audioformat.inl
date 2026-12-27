// Import audio in its native time base, then deliver canonical stereo blocks
// to the same player, activity detector, transcriber and encoder.
struct FilterApi {
 #define FILTER_FUNCS(X) \
 X(Opaque,avfilter_graph_alloc) X(void,avfilter_graph_free,Opaque*) \
 X(Opaque,avfilter_get_by_name,C) X(int,avfilter_graph_create_filter,Opaque*,Opaque,C,C,Opaque,Opaque) \
 X(int,avfilter_link,Opaque,unsigned,Opaque,unsigned) X(int,avfilter_graph_config,Opaque,Opaque) \
 X(int,av_buffersrc_add_frame_flags,Opaque,Frame*,int) X(int,av_buffersink_get_frame,Opaque,Frame*) \
 X(Rate,av_buffersink_get_time_base,Opaque)
 #define DECL(r,n,...) r(*n)(__VA_ARGS__)=nullptr;
 FILTER_FUNCS(DECL)
 #undef DECL
 FilterApi(){
  auto mod=LoadLibraryW((api::root/L"bin/64bit/avfilter-10.dll").c_str());
  check(mod,ncLang::pick("Не удалось загрузить обработку звука","Could not load audio processing"));
  #define RES(r,n,...) n=reinterpret_cast<decltype(n)>(GetProcAddress(mod,#n));check(n!=nullptr,#n);
  FILTER_FUNCS(RES)
  #undef RES
  #undef FILTER_FUNCS
 }
};
inline FilterApi& filtersApi(){static FilterApi a;return a;}
struct AudioFormat {
 FilterApi& a=filtersApi();Opaque graph=a.avfilter_graph_alloc(),source{},tail{},sink{};
 Frame* converted=lib().av_frame_alloc();Rate clock{},original{};
 ~AudioFormat(){if(converted)lib().av_frame_free(&converted);if(graph)a.avfilter_graph_free(&graph);}
 void append(C name,string args){
  check(graph&&converted,ncLang::pick("Мало памяти для звука","Low memory for audio"));Opaque stage{};
  auto filter=a.avfilter_get_by_name(name);check(filter,string(ncLang::pick("Нет фильтра ","Missing filter "))+name);
  ok(a.avfilter_graph_create_filter(&stage,filter,name,args.empty()?nullptr:args.c_str(),nullptr,graph),ncLang::pick("Формат звука","Audio format"));
  if(tail)ok(a.avfilter_link(tail,0,stage,0),ncLang::pick("Соединение дорожки","Track connection"));else source=stage;
  tail=stage;
 }
 void finishGraph(){
  append("abuffersink","");sink=tail;
  ok(a.avfilter_graph_config(graph,nullptr),ncLang::pick("Преобразование звука","Audio conversion"));
  clock=a.av_buffersink_get_time_base(sink);
 }
 void start(Stream*s,int fmt){
  auto p=(Params*)s->codec;original=s->tb;
  append("abuffer","time_base="+std::to_string(original.n)+"/"+std::to_string(original.d)+
   ":sample_rate="+std::to_string(p->sampleRate)+":sample_fmt="+std::to_string(fmt)+
   ":channel_layout="+(p->layout.channels==1?"mono":"stereo"));
  append("aformat","sample_fmts=fltp:sample_rates=48000:channel_layouts=stereo");
  append("asetnsamples","n=1024:p=1");finishGraph();
 }
 template<class Fn>void feed(Frame*f,Fn deliver){
  ok(a.av_buffersrc_add_frame_flags(source,f,8),ncLang::pick("Передача аудио","Audio transfer"));
  for(;;){
   auto r=a.av_buffersink_get_frame(sink,converted);if(r==eof||r==-11)return;
   ok(r,ncLang::pick("Преобразование дорожки","Track conversion"));
   converted->pts=ticks(secs(converted->pts,clock),original);deliver(converted);lib().av_frame_unref(converted);
  }
 }
};
