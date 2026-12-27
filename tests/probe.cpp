#include "../src/runtime.hpp"
using namespace api;
void logger(int lvl,S s,va_list args,P){ if(lvl<=200){vfprintf(stderr,s,args);fprintf(stderr,"\n");} }
int main(){try{
 load(); std::cout<<obs_get_version_string()<<"\n"<<std::flush;
 base_set_log_handler(logger,nullptr);
 check(obs_startup("en-US",nullptr,nullptr),"startup");
 Audio a;check(obs_reset_audio(&a),"audio"); Video v;
 int e=obs_reset_video(&v);check(!e,"video "+std::to_string(e));
 for(auto id:{"obs-outputs","obs-ffmpeg","obs-nvenc","obs-x264","win-capture","win-wasapi","image-source"})std::cout<<id<<" "<<module(id)<<"\n"<<std::flush;
 obs_post_load_modules();
 for(int i=0;i<3;i++){
 auto get=i==0?obs_enum_encoder_types:i==1?obs_enum_output_types:obs_enum_input_types;
 S id;
 for(size_t j=0;get(j,&id);j++){
 std::cout<<id;
 Data d((i==0?obs_encoder_defaults:i==1?obs_output_defaults:obs_get_source_defaults)(id));
 if(d.p)std::cout<<" "<<safe(obs_data_get_json_with_defaults(d.p));
 std::cout<<"\n"<<std::flush;
 if(i==2 && (string(id)=="window_capture"||string(id)=="monitor_capture"||string(id).find("wasapi")==0)){
 P props=obs_get_source_properties(id);
 if(props){for(P p=obs_properties_first(props);p;){
 auto key=obs_property_name(p);std::cout<<"  "<<key;
 if(string(key)=="monitor_id"){for(size_t m=0;m<obs_property_list_item_count(p);m++)std::cout<<" "<<obs_property_list_item_name(p,m);}
 std::cout<<"\n";if(!obs_property_next(&p))break;
 }obs_properties_destroy(props);}
 }
 }}
 obs_shutdown();return 0;
 }catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
