#include <string>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include "model.h"
#include "sites.h"
bool checkRoster();
#include <windows.h>
#define HEAT_TEST
#include "heat.h"
int main(){
 static_assert(shellFits(.46f,.46f,.46f,.28f));
 static_assert(!shellFits(.2f,.3f,.3f,.28f) && !shellFits(2,2,2,.28f));
 static_assert(haloShift(-1.f,1.f)==0.f && haloShift(0.f,2.5f)==-1.25f);
 static_assert(haloShift(-2.5f,0.f)==1.25f && haloShift(3.f,1.f)==0.f);
 static_assert(pickupYaw(0)==0 && pickupYaw(1200)==180 && pickupYaw(2400)==0);
 static_assert(pickupFloor(5,11,10,true)==5);
 static_assert(pickupFloor(11,5,10,true)==11);
 static_assert(pickupFloor(5,5.25f,2,true)==5.25f);
 static_assert(pickupFloor(5,6,2,true)==5);
 static_assert(pickupFloor(5,0,3,false)==5);
 puts("PASS: upper and lower walkways, slope and missing ground");
 static_assert(mapSprite(true)!=mapSprite(false));
 PickupGate gate;
 if(gate.enter(0,0,true,false) || gate.enter(4,0,false,false) || gate.enter(0,0,true,false)) return 13;
 if(gate.enter(4,0,true,false) || !gate.enter(1,0,true,false) || gate.enter(0,0,true,false)) return 14;
 if(gate.enter(4,0,true,false) || gate.enter(0,0,true,true) || gate.enter(0,0,true,false)) return 15;
 if(gate.enter(4,0,true,false) || gate.enter(1,4,true,false) || gate.enter(1,0,true,false)) return 16;
 if(gate.enter(2,0,true,false) || gate.enter(1.01f,0,true,false) || !gate.enter(1,0,true,false)) return 17;
 puts("PASS: distinct map sprites, walk-through, reload, vehicle, claim, floor and replay gates");
 static_assert(needsSpawn(true,5,20,650) && !needsSpawn(false,5,20,650));
 static_assert(!needsSpawn(true,20,20,650) && !needsSpawn(true,5,20,649));
 static_assert(spawnRadius(false,0)==19.f && spawnRadius(true,0)==38.f);
 static_assert(spawnRadius(false,groundAttempts-1)==12.f);
 puts("PASS: Hamlet refill eligibility, cap, timing and alternate radii");
 static_assert(heat::priorityRecord(0xD2E7CF4B0ull) && heat::priorityRecord(0xD34DDC030ull));
 static_assert(heat::priorityRecord(0xD2FAC7EC0ull) && heat::priorityRecord(0xD3D14B870ull));
 static_assert(cleanupDelta(84000)==0 && cleanupDelta(33)==33);
 static_assert(redirectFlight(true,false,2000) && !redirectFlight(true,true,3000));
 static_assert(!redirectFlight(false,false,3000) && !redirectFlight(true,false,1999));
 static_assert(waveAction(2999,false,false,false,0)==WaveAction::Keep);
 static_assert(waveAction(3000,false,false,false,0)==WaveAction::Redirect);
 static_assert(waveAction(7000,true,false,false,1)==WaveAction::Redirect);
 static_assert(waveAction(10000,false,false,false,2)==WaveAction::Replace);
 static_assert(waveAction(15000,true,false,false,2)==WaveAction::Keep);
 static_assert(waveAction(15000,false,true,false,2)==WaveAction::Keep);
 static_assert(waveAction(15000,false,false,true,2)==WaveAction::Keep);
 puts("PASS: stalled NPCs, protected targets and task retries");
 Ledger pending{31,45000,false};
 if(pending.settle(1) || pending.complete(0)!=0) return 9;
 pending.sending=true;
 if(!pending.settle(0) || pending.bank!=45000) return 10;
 pending.sending=true;
 if(pending.settle(45001) || !pending.settle(5000) || pending.bank!=40000 || pending.sending) return 11;
 pending.sending=true;
 if(!pending.settle(40000) || pending.bank || pending.settle(40000)) return 12;
 puts("PASS: full account, partial claims, overpayment guard and replay");
 static_assert(heat::vodkaRange(0xD2FAC7EC0ull) && heat::vodkaRange(0xD3D14B870ull));
 static_assert(!heat::vodkaRange(0xF00000000ull) && !heat::vodkaRange(0xCFFFFFFFFull));
 static_assert(heatPasses==5 && heatTimes[4]==10000);
 static_assert(!cleanupAllowed(100,true,false) && !cleanupAllowed(300,false,true));
 static_assert(cleanupAllowed(10000,false,false) && !cleanupAllowed(15000,false,false));
 static_assert(retryPursuit(3000) && !retryPursuit(6000));
 for(auto tier:heat::kTiers){
   alignas(8) uint32_t record[54]={2,1};
   uintptr_t r=reinterpret_cast<uintptr_t>(record);
   record[48]=record[49]=6;record[52]=tier;
   if(heat::clearRecord(r)) return 6;
   record[53]=heat::kTierTag;record[49]=7;
   if(heat::clearRecord(r)) return 7;
   record[49]=6;
   uint32_t hits[4];
   if(heat::scanChunk(r,sizeof record,hits,4)!=1 || hits[0]!=208 ||
      !heat::clearRecord(r) || record[52] || heat::clearRecord(r)) return 8;
 }
 puts("PASS: six simulated heat tiers and invalid records");
 static_assert(reachableMove(25,25,true) && !reachableMove(25.01f,1,true) && !reachableMove(1,1,false));
 static_assert(!reachableMove(1,26,true) && !reachableMove(25,50,true) && reachableMove(5,20,true));
 for(int i=0;i<countSites;i++) for(int j=0;j<i;j++){
   float x=sites[i].x-sites[j].x,y=sites[i].y-sites[j].y;
   if(x*x+y*y<=40000) printf("Nearby pair: %s and %s\n",sites[i].name,sites[j].name);
 }
 constexpr int expected[]={20,18,15,12,10,15,15,15,15};
 for(auto site:sites) if(site.goal!=expected[site.gun]) return 5;
 puts("PASS: all 25 targets by weapon");
 static_assert(!outsideSite(sites[1],150) && outsideSite(sites[1],150.01f));
 static_assert(!outsideSite(sites[15],100) && outsideSite(sites[15],100.01f));
 for(auto& s:sites) if(outsideSite(s,siteRadius(s)) || !outsideSite(s,siteRadius(s)+.01f)) return 18;
 puts("PASS: immediate boundary exit for all sites");
 if(!checkRoster()) return 4;
 puts("PASS: active NPCs, bodies, reload recovery, end cleanup and retry");
 if(modelKey("a_c_alligator_01")!=0xE16499EB1B7A6734ull ||
    modelKey("prop_am_pu_ammo_box_assault_01a")!=0x09109DBC693A0E3Eull) return 1;
 for(int step=1;step<25;step++){
   if(step%5==0) continue;
   Ledger l;
   for(int i=0;i<25;i++){
     int id=(i*step)%25;
     if(l.complete(id)!=reward(i+1)||l.complete(id)!=0) return 2;
   }
   if(l.bank!=1000000 || l.mask!=0x1ffffff) return 3;
 }
 puts("PASS: model keys, 20 completion orders, 500 replay checks and $1M total");
}
#include "credit.h"
static_assert(resolveKill(false,3000,true,false,true,false,true)==Credit::Wait);
static_assert(resolveKill(true,0,true,false,true,false,false)==Credit::Award);
static_assert(resolveKill(true,100,false,false,true,false,true)==Credit::Wait);
static_assert(resolveKill(true,1500,false,false,true,false,true)==Credit::Award);
static_assert(resolveKill(true,1500,true,false,false,false,true)==Credit::Award);
static_assert(resolveKill(true,1500,false,true,true,false,true)==Credit::Reject);
static_assert(resolveKill(true,1500,true,false,false,true,true)==Credit::Reject);
static_assert(resolveKill(true,1500,false,false,false,false,true)==Credit::Reject);
static_assert(resolveKill(true,1500,false,false,true,false,false)==Credit::Reject);
#include "roster.h"
struct FakePed {
 uint64_t a,b;
 bool operator==(FakePed p)const{return a==p.a && b==p.b;}
};
bool checkRoster(){
 Roster<FakePed> live,loaded;
 for(uint64_t i=1;i<=9;i++) live.records.push_back({{i,0xFFFFFFFFFFFFFFFFull-i},i+100});
 for(uint64_t i=1;i<=4;i++) live.retire(live.records[i-1].ped,200,30000);
 auto gone=[](auto const&){return true;};
 if(live.sweep(1000,gone)) return false;
 loaded.recover(live.encode(),1000);
 if(loaded.records.size()!=9 || loaded.encode()!=live.encode()) return false;
 loaded.sweep(1000,gone);
 if(!loaded.records.empty()) return false;
 live.end(1100);
 live.sweep(1100,[](auto const& e){return e.ped.a!=6;});
 if(live.records.size()!=1 || live.records[0].ped.a!=6) return false;
 live.sweep(1400,gone);
 return live.records.empty();
}

