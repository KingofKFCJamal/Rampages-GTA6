#include <string>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include "model.h"
#include "sites.h"
#include "trophy.h"
bool checkRoster();
#include <windows.h>
#define HEAT_TEST
#include "heat.h"
#include <bitset>
#include "career.h"
#include "fanfare.h"
bool testGold(const char* preview){
 Ledger l;Career c;
 for(int i=0;i<countSites;i++){
   c.earned+=l.complete(i);
   c.record(i,60001,120000);
   if(c.awardGold(l,i,60001,120000)) return false;
   c.record(i,60000,120000);
   if(c.awardGold(l,i,60000,120000)!=40000 || c.allGold()!=(i==countSites-1)) return false;
   if(c.awardGold(l,i,58000,120000)) return false;
 }
 std::stringstream s;c.write(s);Career loaded;
 if(!loaded.read(s,l.mask) || !loaded.allGold() || loaded.awardGold(l,24,55000,120000)) return false;
 if(l.bank!=2000000 || loaded.earned!=2000000) return false;
 puts("PASS: 25/25 gold, $2M combined, no duplicate after reload");
 return !preview || goldFanfare(preview,true);
}
bool checkCareer(){
 Career sample;sample.creditTargets(9,12);sample.creditTargets(9,5);sample.creditTargets(0,8);sample.gold=1;
 if(careerSummary(sample,9)!="Gang kills 17\nEarned $0\nGold medals 1/25" ||
    careerSummary(sample,0)!="Vehicles destroyed 8\nEarned $0\nGold medals 1/25" ||
    careerSummary(sample,10)!="Gang kills 0\nEarned $0\nGold medals 1/25" ||
    careerSummary(sample,1)!="Vehicles destroyed 0\nEarned $0\nGold medals 1/25") return false;
 for(int v:{3,4}){
   std::stringstream old;
   old<<"13 15 15 135000 32768";
   for(int i=0;i<countSites;i++) old<<" "<<(i==15?59000:0);
   if(v==4) old<<" 32768";
   Career migrated;
   if(!migrated.read(old,2130419,v) || migrated.best[15]!=59000 || migrated.gold!=32768 ||
      migrated.paidGold!=(v==4?32768u:0u) || migrated.earned!=135000) return false;
   for(auto n:migrated.targets) if(n) return false;
 }
 Career all;
 for(int i=0;i<countSites;i++) all.creditTargets(i,i+1);
 std::stringstream saved;all.write(saved);Career loaded;
 if(!loaded.read(saved,0)) return false;
 for(int i=0;i<countSites;i++) if(loaded.targets[i]!=unsigned(i+1)) return false;
 puts("PASS: three-line stats, independent totals at 25 sites, RP3/RP4 migration and RP5 reload");
 static_assert(statsNear(5,1.9f,true) && !statsNear(5.01f,0,true) && !statsNear(2,1.91f,true) && !statsNear(1,0,false));
 if(objective(sites[0])!="Destroy 15 vehicles" || objective(sites[9])!="Kill 20 gang members" ||
    objective(sites[9],3)!="Kill 3/20 gang members") return false;
 Ledger replay;replay.mask=2130419;replay.bank=118297;
 Career trial;trial.migrate(replay.mask);
 for(int i=0;i<countSites;i++) if(replay.mask&(1u<<i)){
   if(!trial.record(i,60001,120000) || (trial.gold&(1u<<i))) return false;
   if(!trial.record(i,60000,120000) || replay.complete(i)) return false;
 }
 if(trial.gold!=replay.mask || replay.bank!=118297) return false;
 puts("PASS: nearby stats, objective order and gold replay on all legacy clears");
 Career c;
 c.migrate(2130419);
 auto clears=std::bitset<32>(2130419).count();
 if(c.earned!=int(clears*(clears+1)*1500)) return false;
 if(!c.record(0,60001,120000) || c.gold || !c.record(0,60000,120000) || c.gold!=1) return false;
 if(c.record(0,60100,120000) || c.best[0]!=60000 || c.record(1,120000,120000)) return false;
 c.creditTargets(9,19);c.creditTargets(0,3);
 std::stringstream stream;
 c.write(stream);
 Career restored;
 if(!restored.read(stream,2130419) || restored.gold!=1 || restored.best[0]!=60000 ||
    restored.earned!=c.earned || restored.targets[9]!=19 || restored.targets[0]!=3) return false;
 std::istringstream broken("1 1 1 1 1");
 if(restored.read(broken,1)) return false;
 Options opt;
 for(auto s:sites) if(opt.goal(s)!=s.goal) return false;
 if(opt.bounded("90",120,30,900)!=90 || opt.bounded("30s",120,30,900)!=120 || opt.bounded("-1",120,30,900)!=120) return false;
 Ledger wallet;
 for(int i=0;i<countSites;i++){
   if(!wallet.complete(i,30000,250000) || wallet.complete(i,30000,250000)) return false;
 }
 if(wallet.bank!=10000000) return false;
 alignas(8) uint32_t records[3][54]{};
 for(auto& r:records){r[0]=r[1]=r[48]=r[49]=1;r[52]=heat::kTiers[2];r[53]=heat::kTierTag;}
 heat::Session scope;
 scope.observe(uintptr_t(records[0]),true);
 for(auto& r:records) scope.observe(uintptr_t(r),false);
 records[2][52]=heat::kTiers[3];
 if(scope.clearNew()!=1 || !records[0][52] || records[1][52] || !records[2][52] || scope.clearNew()) return false;
 scope=heat::Session{};
 scope.observe(uintptr_t(records[2]),false);
 records[2][0]=2;
 if(scope.clearNew() || !records[2][52]) return false;
 scope=heat::Session{};
 scope.observe(uintptr_t(records[2]),false);scope.valid=false;
 return !scope.clearNew() && records[2][52];
}
#define HUD_TEST
static bool bounded=true;
static std::string captions;
void drawRect(float x,float y,float w,float h,unsigned){
 bounded &= x>=0 && y>=0 && w>0 && h>0 && x+w<=1 && y+h<=1;
}
void drawText(const char* s,float x,float y,float size,unsigned,int align){
 bounded &= x>=0 && x<=1 && y>=0 && y+size<=1 && size>0 && align>=0 && align<=2;
 captions+=s;captions+='\n';
}
#include "hud.h"
bool testHud(){
 using namespace rampHud;
 for(float ratio:{4.f/3,16.f/9,21.f/9}){
   aspect=ratio;
   for(Anchor pin: {Anchor{.5f,.72f},Anchor{.01f,.23f},Anchor{.99f,.97f}}){
     Panel card(304,gold,&pin);
     if(pin.x==.5f && (fabsf(card.x+card.px(193)-pin.x)>.0001f ||
        fabsf(card.y+304*card.scale-(pin.y-.012f))>.0001f))return false;
     pickup(sites[0],"KZ-59",120,true,true,true,59000,40000,false,true,&pin);
     totals(sites[0],Career{},0,&pin);
   }
   if(Anchor{-.01f,.5f}.visible() || Anchor{.5f,1.1f}.visible())return false;
   for(int i=0;i<countSites;i++){
     auto s=sites[i];
     Career c{};c.targets[i]=37;
     captions.clear();totals(s,c,i);
     if(captions.find(s.gang<0?"Vehicles destroyed":"Gang kills")==std::string::npos ||
        captions.find("37")==std::string::npos)return false;
     captions.clear();pickup(s,"KZ-59",120,false,false,false,0,0,false,false);
     if(captions.find("View stats")!=std::string::npos)return false;
     pickup(s,"KZ-59",120,true,true,true,59000,40000,false,true);
     live(s,"KZ-59",60001,1,80,false);
     live(s,"KZ-59",9900,2,10,true);
     if(captions.find("TURN BACK")==std::string::npos || captions.find("1:01")==std::string::npos)return false;
   }
   captions.clear();
   note.set("RAMPAGE FAILED","Time ran out.|Walk through the skull to retry.",5,alarm,"Key Lento",true);
   note.draw();
   if(captions.find("RAMPAGE FAILED\nTime ran out.")==std::string::npos)return false;
   note.set("RAMPAGE PASSED","Replay for Gold in 1:00 or less.|+$40,000 pending in BuckMe",6,mint,"1 / 25 CLEARED",true);
   note.draw();
   if(captions.find("RAMPAGE PASSED\nReplay for Gold") == std::string::npos)return false;
 }
 return bounded && number(1000000)=="1,000,000" && elapsed(59005)=="0:59.005";
}
int main(int argc,char** argv){
 if(!testHud()){puts("HUD checks failed");return 1;} puts("PASS: ViceHook HUD layouts, stats, warnings and results");
 if(!testGold(argc==3 && std::string(argv[1])=="--preview"?argv[2]:nullptr)) return 55;
 if(argc==2){
   Options o;o.read(argv[1]);
   if(o.seconds!=95 || o.goal(sites[0])!=22 || o.goal(sites[9])!=13 || o.step!=8000 || o.bonus!=0 || o.model!=0 || o.effect!=2) return 52;
   puts("PASS: custom INI loaded");
 }
 if(!checkCareer()) return 51;
 puts("PASS: legacy earnings, gold boundary, replays, records, config limits and scoped heat");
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
 static_assert(mapSprite(true)==0xAD2B7E4Eu);
 trophy::Snapshot before{},after{};
 if(trophy::colorSlot(before,after)!=-1) return 63;
 after.data[19]=trophy::standard;
 if(trophy::colorSlot(before,after)!=19 || trophy::colorSlot(after,after)!=-1) return 63;
 after.data[20]=trophy::standard;
 if(trophy::colorSlot(before,after)!=-1) return 63;
 trophy::Snapshot red{},blue{},yellow{},repeat{};
 red.data[4]=repeat.data[4]=0xAB02;blue.data[4]=0xAB03;yellow.data[4]=0xAB04;
 auto tint=trophy::calibrate(red,blue,yellow,repeat);
 if(tint.index!=4 || tint.mask!=255 || tint.value!=4) return 64;
 repeat.data[4]=0xAB05;
 if(trophy::calibrate(red,blue,yellow,repeat).index!=-1) return 64;
 puts("PASS: default trophy sprite and missing, unchanged or ambiguous tint fallback");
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

static_assert(creditKnockout(true,true,5000,false));
static_assert(!creditKnockout(true,false,0,false));
static_assert(!creditKnockout(true,true,5001,false));
static_assert(!creditKnockout(true,true,250,true));
static_assert(!creditKnockout(false,true,250,false));
static_assert(!creditKnockout(false,true,1500,false));
static_assert(!creditKnockout(false,true,5000,false));
static_assert(gangIncapacitated(false,true,7,false));
static_assert(gangIncapacitated(false,false,1,false));
static_assert(gangIncapacitated(false,false,7,true));
static_assert(!gangIncapacitated(false,false,0,false));
static_assert(!gangIncapacitated(false,false,7,false));
static_assert(!gangIncapacitated(true,true,1,true));
static_assert(creditKnockout(gangIncapacitated(false,false,1,false),true,16,false));
static_assert(!creditKnockout(gangIncapacitated(false,false,7,true),true,16,true));
static_assert(gangIncapacitated(false,false,7,false,true,false));
static_assert(gangIncapacitated(false,false,7,false,false,true));
static_assert(!gangIncapacitated(true,false,7,false,true,true));
constexpr bool checkFinisher(bool targeted,bool rising,int hp){
 MeleeFinish m;
 if(m.update(100,targeted,true,hp,true,true,false))return false;
 return m.update(750,false,false,hp,false,true,rising);
}
static_assert(checkFinisher(true,false,15));
static_assert(!checkFinisher(false,false,15));
static_assert(!checkFinisher(true,true,15));
static_assert(!checkFinisher(true,false,80));
static_assert(rampHud::targetNear(400.f) && !rampHud::targetNear(401.f));
static_assert(rampHud::targetActive(true,false,false,false,false));
static_assert(!rampHud::targetActive(false,false,false,false,false));
static_assert(!rampHud::targetActive(true,true,false,false,false));
static_assert(!rampHud::targetActive(true,false,true,false,false));
static_assert(!rampHud::targetActive(true,false,false,true,false));
static_assert(!rampHud::targetActive(true,false,false,false,true));
constexpr bool checkGameplayView(){
 rampHud::GameplayView v;
 if(!v.visible(100,0,true,false) || !v.visible(100,150,true,false))return false;
 if(v.visible(100,151,true,false) || v.visible(100,8000,true,false))return false;
 if(!v.visible(116,8020,true,false) || v.visible(132,8040,false,false))return false;
 if(v.visible(148,8060,true,true))return false;
 return v.visible(164,8080,true,false);
}
static_assert(checkGameplayView());
