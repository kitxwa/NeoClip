#include "../src/counter.hpp"
#include <cstdio>
#include <vector>
#include <algorithm>
int main(int argc,char**argv){
 constexpr int size=96*32*4;
 std::vector<uint8_t> region(size,127);
 if(counter::recognize(region.data(),384)||counter::recognize(nullptr,384))return 1;
 unsigned random=2;
 for(int k=0;k<2000;++k){
  for(auto&v:region){random=1664525u*random+1013904223u;v=random>>24;}
  if(counter::recognize(region.data(),384))return 2;
 }
 // Synthetic contrast fixtures for short values and obscured digits.
 auto patch=[&](int origin,int row,int id){
  for(int j=0;j<10;j++)for(int x=0;x<10;++x){
   int v=(counter::digits[id][j]>>(x*3))&7;
   int offset=4*((row+j)*96+x+origin);
   region[offset+1]=80+v*22;
  }
 };
 std::fill(region.begin(),region.end(),120);
 for(int i=0;i<3;i++)patch(55+i*10,12,23+i);
 patch(44,12,18);patch(34,12,10);
 if(counter::recognize(region.data(),384)!=0)return 5;
 patch(15,15,26);if(counter::recognize(region.data(),384)!=75)return 6;
 patch(25,15,26);if(counter::recognize(region.data(),384)!=5)return 7;
 if(argc==1){puts("No false readings on blank and noise");return 0;}
 FILE*input=fopen(argv[1],"rb");if(!input)return 3;
 int n=0,ok=0;
 while(fread(region.data(),1,size,input)==size){
  int value=counter::recognize(region.data(),384);
  if(value)ok++;
  printf("%d ",value);n++;
 }
 printf("\n%d/%d\n",ok,n);
 fclose(input);
 return ok*4>=n*3&&ok>0?0:4;
}
