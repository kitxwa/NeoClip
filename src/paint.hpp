#include "language.hpp"
#pragma once
#include "runtime.hpp"
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#include "surface.hpp"
namespace gd=Gdiplus;
struct Palette {const wchar_t* name;DWORD accent,base,side,card;const wchar_t* englishName=nullptr;};
inline constexpr Palette palettes[]={
 {L"Закат",0xffff984e,0xff130d12,0xff1a1016,0xff271920,L"Sunset"},
 {L"Полярная ночь",0xff8dbeff,0xff080e1a,0xff0f182a,0xff162236,L"Polar Night"},
 {L"Лагуна",0xff55def2,0xff061217,0xff0b1c23,0xff112931,L"Lagoon"},
 {L"Северное сияние",0xff6ce9ae,0xff081410,0xff0e1d1b,0xff162a25,L"Aurora"},
 {L"Сакура",0xffff91c7,0xff170d18,0xff201321,0xff301d30,L"Cherry Blossom"},
 {L"Титан",0xffd5deed,0xff0e1014,0xff14171d,0xff20242c,L"Titanium"},
 {L"Ультрафиолет",0xffb49aff,0xff0b0b13,0xff10101b,0xff1a1a29,L"Ultraviolet"}
};
inline constexpr DWORD brandViolet=0xffac8aff,brandFold=0xff7946e5,brandLight=0xffc7a6ff,brandInk=0xff171129;
inline DWORD bg=palettes[6].base,rail=palettes[6].side,panel=palettes[6].card,accent=palettes[6].accent,soft=panel+0x050505,border=panel+0x202022;
constexpr DWORD white=0xfff9f9ff,muted=0xffb7b7cb,green=0xff5be7b2,red=0xffff6477,black=0xff090909;
inline void usePalette(int i){
 auto &p=palettes[std::clamp(i,0,6)];bg=p.base;rail=p.side;panel=p.card;accent=p.accent;
 soft=panel+0x050505;border=panel+0x202022;
}
inline void rounded(gd::GraphicsPath& p,float x,float y,float w,float h,float r){
 r=std::min({r,w*.5f,h*.5f});float d=r*2;
 p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);p.CloseFigure();
}
struct Canvas{
 gd::Graphics& g;
 Surface* d;
 Canvas(gd::Graphics& f,Surface* gpu=nullptr):g(f),d(gpu){g.SetSmoothingMode(gd::SmoothingModeAntiAlias);g.SetTextRenderingHint(gd::TextRenderingHintAntiAliasGridFit);}
 void rect(float x,float y,float w,float h,float r,DWORD c,DWORD edge=0){
  if(d){D2D1_ROUNDED_RECT box{{x,y,x+w,y+h},r,r};
   if(c>>24)d->rt->FillRoundedRectangle(box,d->ink(c));
   if(edge>>24)d->rt->DrawRoundedRectangle(box,d->ink(edge));return;}
  if(r<=0){gd::SolidBrush brush{gd::Color(c)};g.FillRectangle(&brush,x,y,w,h);return;}
  gd::GraphicsPath p;rounded(p,x,y,w,h,r);
  gd::SolidBrush b{gd::Color(c)};g.FillPath(&b,&p);
  if(edge){gd::Pen pen(gd::Color(edge),1);g.DrawPath(&pen,&p);}
 }
 void fade(float x,float y,float w,float h,float r,DWORD a,DWORD b,float angle=30){
  if(d)return d->fade(x,y,w,h,r,a,b,angle);
  gd::GraphicsPath p;rounded(p,x,y,w,h,r);
  gd::LinearGradientBrush f(gd::RectF(x-1,y-1,w+2,h+2),gd::Color(a),gd::Color(b),angle);
  g.FillPath(&f,&p);
 }
 void glow(float x,float y,float rx,float ry,DWORD color,float strength){
  if(strength<=0||rx<=0||ry<=0)return;
  auto c=[&](float t){return (color&0xffffff)|(DWORD(255*std::clamp(strength*t,0.f,1.f))<<24);};
  if(d)return d->halo(x,y,rx,ry,color,strength);
  gd::GraphicsPath path;path.AddEllipse(x-rx,y-ry,rx*2,ry*2);gd::PathGradientBrush brush(&path);
  gd::Color transparent(c(0));int n=1;brush.SetCenterColor(gd::Color(c(1)));brush.SetSurroundColors(&transparent,&n);
  brush.SetBlendBellShape(1);g.FillPath(&brush,&path);
 }
 void line(float x,float y,float X,float Y,DWORD c,float t=1){
  if(d){d->rt->DrawLine({x,y},{X,Y},d->ink(c),t,d->round.Get());return;}
  gd::Pen pen(gd::Color(c),t);pen.SetLineCap(gd::LineCapRound,gd::LineCapRound,gd::DashCapRound);g.DrawLine(&pen,x,y,X,Y);
 }
 void circle(float x,float y,float r,DWORD color){
  if(d){d->rt->FillEllipse({{x,y},r,r},d->ink(color));return;}
  gd::SolidBrush b{gd::Color(color)};g.FillEllipse(&b,x-r,y-r,r*2,r*2);
 }
 void arc(float x,float y,float r,float a,float sweep,DWORD c,float t){
  if(d)return d->arc(x,y,r,a,sweep,c,t);
  gd::Pen pen(gd::Color(c),t);pen.SetLineCap(gd::LineCapRound,gd::LineCapRound,gd::DashCapRound);g.DrawArc(&pen,x-r,y-r,r*2,r*2,a,sweep);
 }
 void txt(wstring s,float x,float y,float w,float h,float size=15,DWORD c=white,int align=0,bool strong=false,const wchar_t*family=nullptr,bool wrap=false){
  if(d)return d->txt(s,x,y,w,h,size,c,align,strong,family,wrap);
  // GDI+ resolves bold via the family style. "Segoe UI Bold" is not a family.
  bool bold=strong&&!family&&size>=28;
  bool mark=family&&!wcscmp(family,L"Arial Black");
  const wchar_t* face=family?family:strong&&!bold?L"Segoe UI Semibold":L"Segoe UI";
  gd::Font font(face,mark?size*.84f:size,mark?gd::FontStyleItalic:bold?gd::FontStyleBold:gd::FontStyleRegular,gd::UnitPixel);
  gd::SolidBrush b{gd::Color(c)};
  gd::StringFormat fmt(gd::StringFormat::GenericTypographic());fmt.SetAlignment(gd::StringAlignment(align));fmt.SetLineAlignment(gd::StringAlignmentCenter);
  if(!wrap)fmt.SetFormatFlags(gd::StringFormatFlagsNoWrap);fmt.SetTrimming(gd::StringTrimmingEllipsisCharacter);
  g.DrawString(s.c_str(),-1,&font,gd::RectF(x,y,w,h),&fmt,&b);
 }
 void icon(wchar_t id,float x,float y,DWORD c=white,float size=17){txt(wstring(1,id),x-14,y-14,28,28,size,c,1,false,L"Segoe MDL2 Assets");}
 void polygon(float x,float y,float scale,DWORD color,std::initializer_list<D2D1_POINT_2F> points){
  if(points.size()<3||points.size()>32)return;
  D2D1_POINT_2F vertices[32];int count=0;
  for(auto pt:points)vertices[count++]={x+pt.x*scale,y+pt.y*scale};
  if(d){
   ComPtr<ID2D1PathGeometry> path;ComPtr<ID2D1GeometrySink> sink;
   if(FAILED(d->factory->CreatePathGeometry(path.GetAddressOf()))||FAILED(path->Open(sink.GetAddressOf())))return;
   sink->BeginFigure(vertices[0],D2D1_FIGURE_BEGIN_FILLED);
   sink->AddLines(vertices+1,count-1);sink->EndFigure(D2D1_FIGURE_END_CLOSED);
   if(SUCCEEDED(sink->Close()))d->rt->FillGeometry(path.Get(),d->ink(color));
  }else{
   gd::PointF poly[32];for(int i=0;i<count;i++)poly[i]=gd::PointF(vertices[i].x,vertices[i].y);
   gd::SolidBrush b{gd::Color(color)};g.FillPolygon(&b,poly,count);
  }
 }
 // Vector outlines from the author's Made-by-Kitxwa.svg. Each contour starts
 // with its ink index and point count. Coordinates are tenths of a viewBox unit.
 void signature(float x,float y,float width,DWORD caption,DWORD name){
  static constexpr short data[]={
#include "kitxwa.inl"
  };
  float scale=width/4840.f;
  for(int ink=0;ink<2;ink++){
   DWORD color=ink?name:caption;
   gd::GraphicsPath cpu;
   ComPtr<ID2D1GeometrySink> sink;
   if(d&&!d->credit[ink]){
    auto &geometry=d->credit[ink];
    if(FAILED(d->factory->CreatePathGeometry(geometry.GetAddressOf()))||
       FAILED(geometry->Open(sink.GetAddressOf()))){geometry.Reset();return;}
   }
   if(!d||sink){
    for(size_t i=0;i<std::size(data);){
     int group=data[i++],n=data[i++];
     if(group==ink){
      if(d)sink->BeginFigure({float(data[i]),float(data[i+1])},D2D1_FIGURE_BEGIN_FILLED);
      else cpu.StartFigure();
      for(int k=1;k<n;k++){
       auto pt=data+i+2*k;
       if(d)sink->AddLine({float(pt[0]),float(pt[1])});
       else cpu.AddLine(x+pt[-2]*scale,y+pt[-1]*scale,x+pt[0]*scale,y+pt[1]*scale);
      }
      if(d)sink->EndFigure(D2D1_FIGURE_END_CLOSED);else cpu.CloseFigure();
     }
     i+=n*2;
    }
   }
   if(d){
    if(sink&&FAILED(sink->Close())){d->credit[ink].Reset();return;}
    D2D1_MATRIX_3X2_F saved;d->rt->GetTransform(&saved);
    d->rt->SetTransform(D2D1::Matrix3x2F(scale,0,0,scale,x,y)*saved);
    d->rt->FillGeometry(d->credit[ink].Get(),d->ink(color));
    d->rt->SetTransform(saved);
   }else{gd::SolidBrush b{gd::Color(color)};g.FillPath(&b,&cpu);}
  }
 }
 void wordmark(float x,float y,float size,float phase){
  const float span=size*5.25f,origin=x-span*phase;
  constexpr float steps[]={0,.25f,.40f,.51f,.68f,.89f,1};
  const DWORD colors[]={white,accent,0xffe6deff,0xffffffff,accent,0xffe6deff,white};
  if(d){
   auto &brush=d->wordBrush;
   if(!brush||d->wordAccent!=accent){
    brush.Reset();
    D2D1_GRADIENT_STOP stops[7];
    for(int j=0;j<7;j++)stops[j]={steps[j],d->color(colors[j])};
    ComPtr<ID2D1GradientStopCollection> collection;
    if(SUCCEEDED(d->rt->CreateGradientStopCollection(stops,7,D2D1_GAMMA_2_2,D2D1_EXTEND_MODE_WRAP,collection.GetAddressOf())))
     d->rt->CreateLinearGradientBrush({{origin,y},{origin+span,y+23}},collection.Get(),brush.GetAddressOf());
    d->wordAccent=accent;
   }
   if(brush){brush->SetStartPoint({origin,y});brush->SetEndPoint({origin+span,y+23});}
   d->txt(L"NeoClip",x,y,span,39,size,white,0,true,nullptr,false,brush.Get());
  }else{
   gd::LinearGradientBrush grad(gd::PointF(origin,y),gd::PointF(origin+span,y+23),gd::Color(white),gd::Color(white));
   gd::Color stops[7];for(int j=0;j<7;j++)stops[j]=gd::Color(colors[j]);
   grad.SetInterpolationColors(stops,steps,7);
   gd::Font font(L"Segoe UI",size,gd::FontStyleBold,gd::UnitPixel);
   gd::StringFormat fmt(gd::StringFormat::GenericTypographic());
   fmt.SetLineAlignment(gd::StringAlignmentCenter);fmt.SetFormatFlags(gd::StringFormatFlagsNoWrap);
   g.DrawString(L"NeoClip",-1,&font,gd::RectF(x,y,span,39),&fmt,&grad);
  }
 }
 void logo(float x,float y,float s,DWORD ink=0){
  auto shade=[&](float gain,int lift){
   DWORD result=0xff000000;
   for(int i=0;i<24;i+=8)result|=DWORD(std::min(255.f,((ink>>i)&255)*gain+lift))<<i;
   return result;
  };
  if(ink==palettes[6].accent)ink=0;
  // Rounded ribbon at native scale, including small tray and overlay sizes.
  line(x+9*s,y+6*s,x+21*s,y+24*s,ink?shade(.61f,0):brandFold,8.4f*s);
  line(x+4*s,y+24*s,x+9*s,y+6*s,ink?ink:brandViolet,8.4f*s);
  line(x+21*s,y+24*s,x+27*s,y+5*s,ink?shade(.73f,69):brandLight,8.4f*s);
 }
};
inline wstring num(int x){return std::to_wstring(x);}
inline wstring clockText(int secs){wchar_t s[50];swprintf(s,50,L"%02d:%02d",secs/60,secs%60);return s;}
inline wstring clipTime(double seconds,bool editor=false){
 int ticks=int(std::lround(std::clamp(seconds,0.,864000.)*100.));
 int whole=ticks/100,frac=ticks%100;
 wstring suffix=(frac<10?ncLang::pick(L",0",L".0"):ncLang::pick(L",",L"."))+num(frac);
 if(!editor&&whole<60)return num(whole)+suffix+ncLang::pick(L" с",L" s");
 auto clock=whole<3600?clockText(whole):num(whole/3600)+L":"+clockText(whole%3600);
 return clock+(editor||frac?suffix:L"");
}
inline wstring clipClock(double seconds){
 if(seconds>0&&seconds<1)return clipTime(seconds,true);
 int total=int(std::lround(std::clamp(seconds,0.,864000.)));
 return total<3600?clockText(total):num(total/3600)+L":"+clockText(total%3600);
}
inline HICON mark(DWORD dot,int size=32){
 // Use the same embedded multi-resolution N for the app, taskbar and tray.
 auto icon=reinterpret_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(32512),IMAGE_ICON,size,size,LR_DEFAULTCOLOR));
 if(!dot&&icon)return icon;
 gd::Bitmap b(size,size,PixelFormat32bppARGB);
 {
  gd::Graphics g(&b);g.Clear(gd::Color(0,0,0,0));
  if(icon){
   auto dc=g.GetHDC();DrawIconEx(dc,0,0,icon,size,size,0,nullptr,DI_NORMAL);g.ReleaseHDC(dc);DestroyIcon(icon);
  }
  g.ScaleTransform(size/64.f,size/64.f);
  Canvas p(g);
  if(!icon){p.rect(0,0,64,64,15,brandInk);p.logo(6,7,1.67f);}
  if(dot){p.circle(52,52,12,brandInk);p.circle(52,52,8.75f,dot);}
 }
 HICON result{};b.GetHICON(&result);return result;
}
