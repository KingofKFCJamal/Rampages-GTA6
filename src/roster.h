#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

// The combat slots are reusable. Ownership lasts until deletion is confirmed.
template<class PedRef> struct Roster {
 struct Entry { PedRef ped; uint64_t model; bool retiring=false; unsigned since=0; unsigned delay=0; };
 std::vector<Entry> records;
 void retire(PedRef ped,unsigned t,unsigned delay){
   for(auto& r:records) if(r.ped==ped){ r.retiring=true;r.since=t;r.delay=delay; }
 }
 void end(unsigned t){
   for(auto& r:records){r.retiring=true;r.since=t;r.delay=0;}
 }
 template<class Cleanup> bool sweep(unsigned t,Cleanup cleanup){
   bool changed=false;
   for(auto it=records.begin();it!=records.end();){
     if(it->retiring && t-it->since>=it->delay && cleanup(*it)){
       it=records.erase(it);changed=true;
     } else ++it;
   }
   return changed;
 }
 std::string encode() const {
   std::string value;
   for(auto& r:records){
     char line[64];
     snprintf(line,sizeof line,"%016llX%016llX%016llX",static_cast<unsigned long long>(r.ped.a),
       static_cast<unsigned long long>(r.ped.b),static_cast<unsigned long long>(r.model));
     value+=line;
   }
   return value;
 }
 void recover(const std::string& value,unsigned t){
   if(value.size()%48) return;
   for(size_t i=0;i<value.size();i+=48){
     unsigned long long a=0,b=0,m=0;
     if(sscanf_s(value.c_str()+i,"%16llx%16llx%16llx",&a,&b,&m)==3 && (a||b) && m)
       records.push_back({PedRef{a,b},m,true,t,0});
   }
 }
};
