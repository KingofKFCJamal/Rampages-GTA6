#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

// ViceHook uses normalized window coordinates. Design the panel in 1080p units.
namespace rampHud {
using Color=unsigned;
constexpr Color ink=0x101122F5,bar=0x22243BF8,line=0x3C3D57FF,white=0xFFF9F2FF,
 muted=0xC2C5DAFF,pink=0xFF579EFF,mint=0x51E6D3FF,gold=0xFFCF60FF,alarm=0xFF715CFF;
inline float aspect=16.f/9;
inline void viewport(){
#ifndef HUD_TEST
 static ULONGLONG next=0;
 auto ms=GetTickCount64();
 if(ms<next) return;
 next=ms+1000;
 HWND w=GetForegroundWindow();
 DWORD pid=0;RECT r{};
 if(w && GetWindowThreadProcessId(w,&pid) && pid==GetCurrentProcessId() &&
    GetClientRect(w,&r) && r.bottom>0 && r.right>0)
   aspect=float(r.right)/r.bottom;
#endif
}
inline std::string number(unsigned long long value){
 auto s=std::to_string(value);
 for(int i=int(s.size())-3;i>0;i-=3) s.insert(i,",");
 return s;
}
inline std::string timer(unsigned seconds){
 char buf[24];snprintf(buf,sizeof buf,"%u:%02u",seconds/60,seconds%60);return buf;
}
inline std::string elapsed(unsigned ms){
 char part[8];snprintf(part,sizeof part,".%03u",ms%1000);return timer(ms/1000)+part;
}
constexpr bool targetNear(float squaredDistance){
 return squaredDistance>=0 && squaredDistance<=20.f*20.f;
}
constexpr bool targetActive(bool armed,bool credited,bool pending,bool retiring,bool dead){
 return armed && !credited && !pending && !retiring && !dead;
}
// Script ticks can continue while the simulation is paused. Ignore isolated
// repeated samples while matching the Fight Club pause and fade checks.
struct GameplayView {
 unsigned previous=0;
 unsigned long long advancedAt=0;
 bool initialized=false;
 constexpr bool visible(unsigned game,unsigned long long wall,bool fadedIn,bool escape){
   if(!initialized || game!=previous){
     previous=game;advancedAt=wall;initialized=true;
   }

   return wall-advancedAt<=150 && fadedIn && !escape;
 }
};
struct Anchor {
 float x,y;
 bool visible()const{return x>=0 && x<=1 && y>=0 && y<=1;}
};
struct Panel {
 float x,y,scale;
 Color accent;
 static constexpr float width=386;
 float px(float a)const{return a*scale/aspect;}
 void rect(float u,float v,float w,float h,Color c)const{
   drawRect(x+px(u),y+v*scale,px(w),h*scale,c);
 }
 void text(const std::string& s,float u,float v,float size,Color c,int align=0,float max=350)const{
   if(s.empty())return;
   float fit=std::min(size,max/(.65f*float(s.size())));
   drawText(s.c_str(),x+px(u),y+v*scale,fit*scale,c,align);
 }
 Panel(float h,Color a,const Anchor* pin=nullptr):accent(a){
   viewport();
   scale=std::min(1.f/1080.f,aspect/460.f);
   x=.974f-px(width);
   y=.205f;
   if(pin){
     // Keep a small gap above the pickup, including when switching to stats.
     float bottom=pin->y-.012f;
     scale=std::min(scale,std::max(.72f*scale,(bottom-.02f)/h));
     x=std::clamp(pin->x-px(width/2),.012f,.988f-px(width));
     y=std::max(.02f,bottom-h*scale);
   }
   rect(3,5,width,h,0x070815AA);
   rect(0,0,width,h,ink);
   rect(0,0,width,4,a);
   rect(0,4,width,41,bar);
   // Geometric skull with open eye sockets and a split jaw.
   rect(21,14,14,3,a);rect(18,17,20,12,a);rect(21,29,14,3,a);
   for(int i=0;i<3;i++)rect(22.f+5*i,32,3,4,a);
   rect(21,21,5,5,ink);rect(30,21,5,5,ink);rect(27,27,2,3,ink);
   text("RAMPAGE",49,13,20,a);
 }
 void tag(const std::string& s)const{text(s,368,15,16,white,2,212);}
 void row(float v,const std::string& label,const std::string& value,Color c=white)const{
   text(label,18,v,18,muted,0,175);text(value,368,v-1,20,c,2,168);
 }
 void key(float top,const char* letter,const std::string& action)const{
   rect(18,top,26,24,accent);text(letter,31,top+1,18,ink,1);
   text(action,55,top+1,18,white,0,312);
 }
};
inline void live(const Site& s,const char* weapon,unsigned left,int score,int meters,bool edge){
 const bool urgent=left<=10000;
 Panel p(206,edge||urgent?alarm:pink);
 p.tag(s.name);
 p.text("TIME LEFT",18,58,16,muted);
 p.text(s.gang<0?"VEHICLES":"GANG KILLS",368,58,16,muted,2);
 p.text(timer((left+999)/1000),16,75,43,urgent?alarm:white);
 p.text(std::to_string(score)+" / "+std::to_string(s.goal),368,75,39,mint,2,195);
 p.rect(18,131,350,7,line);
 float fill=std::clamp(float(score)/s.goal,0.f,1.f);
 if(fill>0) p.rect(18,131,350*fill,7,mint);
 p.row(149,weapon,std::to_string(meters)+" m to edge",edge?alarm:white);
 if(edge)p.text("TURN BACK",18,177,17,alarm);
 else if(left>=60000)p.text("GOLD  /  "+timer((left-60000)/1000)+" left to qualify",18,177,16,gold);
 else p.text(s.gang<0?"Destroy vehicles":"Kill gang members",18,177,16,muted);
}
inline void pickup(const Site& s,const char* weapon,unsigned seconds,bool done,bool medal,bool paid,
                   unsigned best,int bank,bool paused,bool canStats,const Anchor* pin=nullptr){
 Color a=medal?gold:done?mint:pink;
 float v=164+(best?32.f:0.f);
 Panel p(v+64+(canStats?32:0)+12,a,pin);
 p.tag(medal?"GOLD":done?"COMPLETED":"AVAILABLE");
 p.text(s.name,18,54,27,white);
 p.text(objective(s),18,91,19,white,0,265);p.text(timer(seconds),368,91,19,muted,2);
 p.row(121,weapon,done?(paid?"Replay  /  $0":"Gold  +$40,000"):"First clear",a);
 if(best)p.row(151,"Personal best",elapsed(best),a);
 p.rect(18,v-10,350,1,line);
 p.text(done?"Walk through to replay":"Walk through to start",18,v,19,a);v+=32;
 p.key(v,"B",paused?"Check balance":bank?"Claim $"+number(bank):"Check balance");
 if(canStats)p.key(v+32,"T","View stats");
}
inline void totals(const Site& s,const Career& c,int id,const Anchor* pin=nullptr){
 Panel p(196,mint,pin);p.tag("STATISTICS");
 p.text(s.name,18,54,27,white);
 p.row(94,s.gang<0?"Vehicles destroyed":"Gang kills",number(c.targets[id]));
 p.row(126,"Total earned","$"+number(c.earned),mint);
 p.row(158,"Gold medals",std::to_string(std::bitset<32>(c.gold).count())+" / 25",gold);
}
struct Notice {
 std::string title,tag;
 std::vector<std::string> lines;
 unsigned long long until=0;
 Color color=pink;
 bool center=false;
 unsigned long long started=0;
 void result(unsigned long long tick)const{
   float fade=std::min({1.f,float(tick-started)/220.f,float(until-tick)/550.f});
   auto tint=[fade](Color c){return (c&0xffffff00u)|unsigned((c&255u)*fade);};
   float y=.46f+.013f*(1.f-fade);
   viewport();
   auto label=[&](const std::string& s,float top,float size,Color c){
     if(s.empty())return;
     float width=.65f*size*float(s.size())/aspect;
#ifndef HUD_TEST
     using Measure=float(*)(const char*,float);
     static auto measure=reinterpret_cast<Measure>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"),"getTextWidth"));
     if(measure)width=measure(s.c_str(),size);
#endif
     if(width>.84f)size*=.84f/width;
     drawText(s.c_str(),.5015f,top+.003f,size,tint(0x000000bf),1);
     drawText(s.c_str(),.5f,top,size,tint(c),1);
   };
   std::string detail=tag;
   for(size_t i=1;i<lines.size();++i)detail+="   /   "+lines[i];
   drawRect(0,0,1,1,tint(0x08051056));
   drawRect(0,y-.066f,1,.218f,tint(0x090710c8));
   label(title,y-.050f,.084f,color==alarm?0xff5266ff:color);
   drawRect(.457f,y+.051f,.086f,.0025f,tint(0xff80aeff));
   if(!lines.empty())label(lines.front(),y+.066f,.027f,0xfffaffff);
   label(detail,y+.109f,.020f,muted);
 }
 void set(const std::string& heading,const std::string& body,float seconds,Color c=pink,
          const std::string& badge="",bool big=false){
   title=heading;tag=badge;lines.clear();center=big;color=c;
   started=GetTickCount64();
   until=started+static_cast<unsigned long long>(seconds*1000);
   size_t start=0;
   while(start<body.size()){
     size_t end=body.find_first_of("|\n",start);
     if(end==std::string::npos)end=body.size();
     if(end-start>34){
       auto cut=body.rfind(' ',start+34);
       end=cut!=std::string::npos && cut>start?cut:start+34;
     }
     if(end>start)lines.push_back(body.substr(start,end-start));
     start=body.find_first_not_of(" |\n",end);
   }
 }
 bool visible()const{return GetTickCount64()<until;}
 void draw()const{
   auto tick=GetTickCount64();
   if(tick>=until)return;
   if(center){result(tick);return;}
   Panel p(104+29.f*float(lines.size()),color);p.tag(tag);
   p.text(title,18,53,28,color);
   float y=92;
   for(const auto& s:lines){p.text(s,18,y,19,y==92?white:muted);y+=29;}
 }
};
inline Notice note;
}
