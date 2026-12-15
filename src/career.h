#pragma once
#include <sstream>
#include <charconv>
#include "sites.h"

struct Options {
 unsigned seconds=120;
 int goals[6]={20,18,15,12,10,15};
 int step=3000, bonus=25000, model=1, effect=0;
 unsigned limit()const{return seconds*1000u;}
 int goal(const Site& s)const{return goals[s.gang<0?5:s.gun];}
 static int bounded(const std::string& s,int fallback,int lo,int hi){
   int v=0;
   auto end=s.data()+s.size();
   auto r=std::from_chars(s.data(),end,v);
   return r.ec==std::errc{} && r.ptr==end && v>=lo && v<=hi?v:fallback;
 }
 void read(const std::string& path){
   auto get=[&](const char* key,int def,int lo,int hi,const char* group="Gameplay"){
     char buf[64]{};
     GetPrivateProfileStringA(group,key,"",buf,sizeof buf,path.c_str());
     return bounded(buf,def,lo,hi);
   };
   seconds=get("Seconds",120,30,900);
   const char* keys[]={"Rifle","SMG","Shotgun","Handgun","Sniper","Vehicles"};
   for(int i=0;i<6;i++) goals[i]=get(keys[i],goals[i],1,100);
   step=get("RewardStep",3000,1,30000);
   bonus=get("FinalBonus",25000,0,250000);
   model=get("Model",1,0,2,"Pickup");
   effect=get("Effect",0,0,2,"Pickup");
 }
};
struct Career {
 unsigned long long targets[countSites]{};
 void creditTargets(int id,int score){
   if(id>=0 && id<countSites && score>0) targets[id]+=static_cast<unsigned>(score);
 }
 int earned=0;
 unsigned paidGold=0;
 unsigned gold=0,best[countSites]{};
 void migrate(unsigned mask){
   int n=0;
   for(unsigned bits=mask;bits;bits>>=1) if(bits&1) earned+=reward(++n);

 }
 bool record(int id,unsigned ms,unsigned limit){
   if(ms>=limit) return false;
   if(limit-ms>=60000) gold|=1u<<id;
   if(!ms) ms=1;
   if(best[id] && best[id]<=ms) return false;
   best[id]=ms;return true;
 }
 int awardGold(Ledger& ledger,int id,unsigned ms,unsigned limit){
   const unsigned bit=1u<<id;
   if(ms>=limit || limit-ms<60000 || !(gold&ledger.mask&bit) || (paidGold&bit)) return 0;
   paidGold|=bit;
   ledger.bank+=40000;
   earned+=40000;
   return 40000;
 }
 bool allGold()const{return paidGold==((1u<<countSites)-1);}
 void write(std::ostream& out)const{
   out<<earned<<" "<<gold;
   for(auto t:best) out<<" "<<t;
   out<<" "<<paidGold;
   for(auto n:targets) out<<" "<<n;
   out<<"\n";
 }
 bool read(std::istream& in,unsigned mask,int version=5){
   if(version<3 || version>5) return false;
   if(version<5){
     // Earlier ledgers did not store the site responsible for each credit.
     unsigned long long attempts,kills,vehicles;
     if(!(in>>attempts>>kills>>vehicles)) return false;
   }
   if(!(in>>earned>>gold) || (gold&~mask) || earned<0 || earned>11000000) return false;
   for(int i=0;i<countSites;i++){
     if(!(in>>best[i]) || best[i]>=900000 || (best[i] && !(mask&(1u<<i))) || (!best[i] && (gold&(1u<<i)))) return false;
   }
   if(version>=4 && (!(in>>paidGold) || (paidGold&~gold))) return false;
   if(version==5) for(auto& n:targets) if(!(in>>n)) return false;
   return true;
 }
};
constexpr bool statsNear(float distance,float vertical,bool standing){
 return standing && distance>=0 && distance<=5.f && vertical>=0 && vertical<=1.9f;
}
inline std::string objective(const Site& site,int progress=-1){
 const bool vehicle=site.gang<0;
 std::string label=vehicle?"Destroy ":"Kill ";
 if(progress>=0) label+=std::to_string(progress)+"/";
 label+=std::to_string(site.goal);
 label+=vehicle?" vehicle":" gang member";
 if(site.goal!=1) label+="s";
 return label;
}
inline std::string careerSummary(const Career& c,int id){
 unsigned medals=0;
 for(unsigned bits=c.gold;bits;bits>>=1) medals+=bits&1u;
 return (sites[id].gang<0?"Vehicles destroyed ":"Gang kills ")+std::to_string(c.targets[id])+
   "\nEarned $"+std::to_string(c.earned)+"\nGold medals "+std::to_string(medals)+"/25";
}
