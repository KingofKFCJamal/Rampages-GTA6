#pragma once
#include <cstdint>
namespace trophy {
// Only inspect the portion covered by the existing build-specific label binding.
constexpr int words=0x14c/4;
constexpr uint32_t standard=0x3F14D352u, yellow=0x96085F9Cu;
struct Snapshot { uint32_t data[words]{}; };
inline int colorSlot(const Snapshot& original,const Snapshot& styled){
 int slot=-1;
 for(int i=0;i<words;i++){
   if(styled.data[i]!=standard) continue;
   if(slot!=-1 || original.data[i]==standard) return -1;
   slot=i;
 }
 return slot;
}
}
namespace trophy {
struct Tint { int index=-1; uint32_t mask=0,value=0; };
// Two independent red styles must agree. Reject IDs, multiple candidates and
// unrelated changes. A palette index may share a word with other properties.
inline Tint calibrate(const Snapshot& red,const Snapshot& blue,const Snapshot& gold,const Snapshot& redAgain){
 Tint out;
 for(int i=0;i<words;i++){
   auto r=red.data[i],b=blue.data[i],y=gold.data[i];
   if(r!=redAgain.data[i] || r==b || b==y || r==y) continue;
   uint32_t mask=0;
   if(y==yellow) mask=~0u;
   else if((y>>24)==255 && (r>>24)==255 && (b>>24)==255 &&
           ((r&255u)>(b&255u))!=(((r>>16)&255u)>((b>>16)&255u)) &&
           ((y>>8)&255u)>100) mask=~0u;
   else for(int j=0;j<32;j+=8){
     uint32_t m=255u<<j;
     if(!(((r^y)|(b^y))&~m)) mask=m;
   }
   if(!mask) continue;
   if(out.index>=0) return {};
   out={i,mask,y&mask};
 }
 return out;
}
}
