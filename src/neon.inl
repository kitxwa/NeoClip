 // Accent is the readable text colour. Deep gradients use a separate pair of stops.
 bool violet()const{return c.theme==6;}
 static constexpr DWORD rose=0xffff4d85;
 static constexpr float contentOffset=-46.f;
 DWORD keyColor()const{return violet()?0xff814aff:accent;}
 void lightButton(Canvas&p,float x,float y,float w,float ht,float radius,float hover,bool rec=false){
  auto color=rec?rose:keyColor();
  auto left=rec?0xffff3964:violet()?0xff9450ff:tint(color,white,.1f);
  auto right=rec?0xffd91751:violet()?0xff6327df:tint(accent,rail,.14f);
  p.glow(x+w*.5f,y+ht*.7f,w*.59f,ht*1.05f,color,.16f+hover*.18f);
  p.fade(x,y,w,ht,radius,tint(left,white,.09f*hover),tint(right,white,.10f*hover),18);
  p.fade(x+1,y+1,w-2,ht-2,radius-1,0x15ffffff,0x00ffffff,90);
  p.rect(x+.5f,y+.5f,w-1,ht-1,radius-.5f,0,opacity(white,.21f+hover*.18f));
  p.line(x+radius+2,y+1,x+w*.52f,y+1,opacity(white,.15f+.18f*hover));
 }
 void wave(Canvas&p,float x,float y,float width,float height,DWORD ink,int count=9){
  // A single multi-figure path keeps fine filaments crisp at each window DPI.
  ComPtr<ID2D1PathGeometry> path;ComPtr<ID2D1GeometrySink> sink;
  if(p.d&&(FAILED(p.d->factory->CreatePathGeometry(path.GetAddressOf()))||FAILED(path->Open(sink.GetAddressOf()))))return;
  for(int j=0;j<count;j++){
   float t=(float(j)/(count-1)-.5f)*2;
   D2D1_POINT_2F a{x,y},b{x+width*.43f,y-height*(1.1f+t*.88f)},c{x+width*.64f,y+height*(1.35f+t*.61f)},d{x+width,y+t*height*.22f};
   if(p.d){
    sink->BeginFigure(a,D2D1_FIGURE_BEGIN_HOLLOW);sink->AddBezier({b,c,d});sink->EndFigure(D2D1_FIGURE_END_OPEN);
   }else{
    gd::Pen pen(gd::Color(ink),.76f);p.g.DrawBezier(&pen,a.x,a.y,b.x,b.y,c.x,c.y,d.x,d.y);
   }
  }
  if(p.d){sink->Close();p.d->rt->DrawGeometry(path.Get(),p.d->ink(ink),.76f);}
 }
 // Two moving layers. The front layer has a second tint with identical
 // geometry, so starting a capture never resets the phase or rebuilds it.
 studio::Shot ribbons[3];
 static constexpr DWORD captureRed=0xffff2944;
 float captureMix=0;
 void updateCaptureTint(){
  float t=motion.value(1984,live()?1.f:0.f,680.f);
  captureMix=t*t*(3-2*t);
 }
 int backdropTheme=-1;
 bool ambient=false;
 double waveClock=0,lastWave=0,ambientPeriod=1000./60;
 void bakeRibbons(){
  constexpr int w=1536,ht=992;
  for(auto &layer:ribbons){
   layer.w=w;layer.h=ht;
   layer.pixels=std::make_shared<std::vector<unsigned char>>(w*ht*4);
  }
  auto &theme=palettes[c.theme];
  auto base=tint(theme.base,theme.card,.35f);
  DWORD rim=violet()?0xff885aff:tint(theme.accent,theme.side,.24f);
  DWORD haze=violet()?0xff6725fa:tint(theme.accent,theme.side,.4f);
  constexpr DWORD echo[]={0xffff2c52,0xff755bff,0xff297cff,0xff00c8fa,0xff8842ff,0xff8699bb,0xffff44a6};
  auto component=[](DWORD rgb,int ch){return float((rgb>>(ch*8))&255);};
  auto bell=[](float d){return 1.f/(1.f+d*d);};
  auto silk=[&](float d,float gap,int n){
   const float z=d/gap;
   if(z<0||z>=1)return 0.f;
   float v=z*n,line=v-floorf(v);
   return (1-z)*(.17f+.45f*bell(10*(line-.5f))+.46f*bell(7*z));
  };
  for(int i=0;i<w;i++){
   float u=float(i)/w;
   float peak=320.f-102.f*sinf(u*6.92f-4.25f)-36*u;
   float fold=285.f-77.f*sinf(u*6.85f-1.42f)+28*u;
   float lower=384.f-73.f*sinf(u*6.6f-4.8f)-34*u;
   float spread=33.f+104.f*std::pow(sinf(u*6.2f+.25f),2.f);
   float depth=25.f+87.f*std::pow(cosf(u*5.7f-.35f),2.f);
   float warm=std::clamp(2.4f*(.92f-u),0.f,1.f);
   float t=std::clamp((u-.04f)*1.8f,.0f,1.f),k=t*t*(3-2*t);
   DWORD second=tint(haze,echo[c.theme],warm);
   unsigned grain=i*91841+713;
   for(int j=0;j<ht;++j){
    float y=j*.5f,d=y-peak,e=y-fold,f=y-lower;
    float back=(bell(e/39)*.3f+silk(-e,depth,23)*.71f+.43f*bell(e*.71f))*(.48f+.52f*k);
    float band=bell(f/23)*.16f+silk(f,depth,22)*.42f;
    float front=bell(d/44)*.3f+silk(d,spread,26)*.96f+.47f*bell(d/2.5f);
    float fog=bell(d/135)*.15f+bell(e/124)*.10f+bell(f/127)*.074f;
    float shine=.33f*bell(e*1.35f)+.21f*bell(f*1.23f);
    float flash=.61f*bell(d*1.36f);
    grain=1664525u*grain+1013904223u;
    float noise=(float(grain>>24)-127.f)*.014f;
    auto dst=ribbons[0].pixels->data()+(j*w+i)*4;
    auto top=ribbons[1].pixels->data()+(j*w+i)*4;
    auto active=ribbons[2].pixels->data()+(j*w+i)*4;
    int a=0;
    for(int ch=0;ch<3;ch++){
     float low=component(base,ch)+component(haze,ch)*(fog*(.54f+k)+band)+back*component(second,ch);
     dst[ch]=static_cast<unsigned char>(std::clamp(low+shine*211+noise,0.f,255.f));
     float v=(front*component(rim,ch)+flash*250)*(.27f+.73f*k);
     top[ch]=static_cast<unsigned char>(std::clamp(v,0.f,255.f));a=std::max(a,int(top[ch]));
    }
    dst[3]=255;top[3]=static_cast<unsigned char>(a);
    // BGRA premultiplied. Keep the fine white highlight on the red crest.
    float strength=.27f+.73f*k;
    float highlight=flash*260*strength;
    auto channel=[&](float v){return static_cast<unsigned char>(std::min(255.f,v*front*strength+highlight));};
    active[0]=channel(45);active[1]=channel(16);active[2]=channel(255);active[3]=active[2];
   }
  }
  backdropTheme=c.theme;
 }
 void sourceBackdrop(Canvas&p){
  if(backdropTheme!=c.theme)bakeRibbons();
  ambientPeriod=p.d?1000./60:1000./24;
  ambient=motion.allowed&&!sheet&&!lastSheet&&h&&GetForegroundWindow()==h&&IsWindowVisible(h)&&!IsIconic(h);
  if(ambient&&lastWave>0)waveClock+=std::clamp(motion.now-lastWave,0.,45.);
  lastWave=ambient?motion.now:0;
  constexpr double loopMs=480000.; // 37–60 s per drift cycle, no jump at wrap.
  float t=motion.allowed?float(fmod(waveClock,loopMs)*(6.283185307179586/loopMs)):0.f;
  picture(p,ribbons[0],32,93,706,461,true,.5f+.37f*sinf(t*8),18,false,.5f+.39f*sinf(t*11),1.085f+.022f*sinf(t*5));
  const float x=.5f-.43f*sinf(t*9),y=.5f-.32f*sinf(t*13),zoom=1.09f-.027f*sinf(t*7);
  if(captureMix<1)picture(p,ribbons[1],32,93,706,461,true,x,18,true,y,zoom,1-captureMix);
  if(captureMix>0)picture(p,ribbons[2],32,93,706,461,true,x,18,true,y,zoom,captureMix);
 }
