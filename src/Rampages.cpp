#include "support.h"
#include "MenuVisibility.h"
#include "sites.h"
#include <vector>
#include <bitset>
#include <algorithm>
#include "heat.h"
struct Weapon { Hash key; const char* name; };
static_assert(joaat("blip_emoji_skull")==mapSprite(false) && joaat("blip_trophy")==mapSprite(true));
constexpr Weapon guns[]={
 {0x5DD5E66D,"KZ-59"},{0x78F78BAD,"PD-90"},{0xF238661C,"Moreland 850"},
 {0x63701876,"Duke 1922"},{0x2F824957,"FF-SR"},{0x1FEF3CBD,"H-AT"},
 {0xD1882243,"M350"},{0x7115D13A,"GLR40"},{0x9A605B86,"Boomer"}
};
constexpr const char* gangs[]={"Cash City","Final Chapter","Guardia","Kingfishers","Kolt & Associates","M7 Mara","La Polilla Negra","San4San"};
constexpr const char* models[]={"cashcity","finalchapter","guardia","kingfishers","koltandassoc","m7mara","polillanegra","san4san"};
#include "career.h"
#include "hud.h"
#include "fanfare.h"
#pragma comment(lib,"winmm.lib")
Options config;
Career stats;
Ledger ledger;
bool dirty=false;
void announce(const char* text,float duration=3.5f){
 rampHud::note.set("Rampages",text,duration);
 logLine(text);
}
bool save(){
 auto file=pluginPath("Rampages.dat"),tmp=file+".new";
 std::ofstream out(tmp);
 out<<"RP5 "<<ledger.mask<<" "<<ledger.bank<<" "<<ledger.sending<<"\n";
 stats.write(out);
 out.close();
 dirty=!out || !MoveFileExA(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
 if(dirty) announce("Rampages: save failed. Check mods folder permissions.");
 return !dirty;
}
bool load(){
 auto path=pluginPath("Rampages.dat");
 std::ifstream in(path);
 if(!in) return GetFileAttributesA(path.c_str())==INVALID_FILE_ATTRIBUTES && save();
 std::string version;
 if(!(in>>version>>ledger.mask>>ledger.bank>>ledger.sending) || ledger.mask>=(1u<<countSites) || ledger.bank<0) return false;
 if(version=="RP3" || version=="RP4" || version=="RP5") return stats.read(in,ledger.mask,version[2]-'0') && ledger.bank<=stats.earned;
 if((version!="RP1" && version!="RP2") || ledger.bank>1000000) return false;
 stats.migrate(ledger.mask);
 stats.earned=std::max(stats.earned,ledger.bank);
 return true;
}
bool prepare(){
 ledger.sending=true;
 if(save()) return true;
 ledger.sending=false;
 return false;
}
void reportBalance(bool notify){
 wallet::BankSnapshot s{};
 auto r=wallet::readBank(s);
 if(r!=wallet::Result::Ok){
   if(notify) announce("BuckMe balance unavailable");
   return;
 }
 wallet::reportBank(s);
 if(notify){
   char line[160];
   snprintf(line,sizeof line,"Bank total $%lld | First account $%lld | Rewards pending $%d",s.total,s.first,ledger.bank);
   announce(line,6.f);
 }
}
void serviceFrame();
void collect(){
 if(!ledger.bank || dirty || ledger.sending) return;
 int paid=0;
 auto r=wallet::deposit(ledger.bank,prepare,serviceFrame,paid);
 char line[180];
 snprintf(line,sizeof line,"Rampages: BuckMe result=%d pending=%d paid=%d",int(r),ledger.bank,paid);
 logLine(line);
 if(dirty) return;
 if(ledger.sending){
   if(r==wallet::Result::Faulted || r==wallet::Result::Unconfirmed){
     announce("BuckMe transfer unconfirmed. Claims paused to prevent duplicate payment.",6.f);
     return;
   }
   if(!ledger.settle(paid) || !save()) return;
 }
 if(paid) snprintf(line,sizeof line,"BuckMe received $%d | $%d pending | Save your game",paid,ledger.bank);
 else snprintf(line,sizeof line,"BuckMe accepted $0 | $%d pending | Press B later to retry",ledger.bank);
 announce(line,6.f);
}
struct Target { Entity id; bool hit=false; };
std::vector<Target> cars;
Ped foes[5]{},owner;
Object pickup,beacon;
PickupGate gate;
constexpr const char* pickupKey="RAMPAGES_PICKUP";
constexpr const char* beaconKey="RAMPAGES_BEACON";
int wrapMode=0;
constexpr int orbitCount=8;
Object orbit[orbitCount]{};
unsigned nextOrb=0;
int orbCount=0;
float skullSize=.26f;
Vector3 skullCenter{};
std::string orbKey(int i){return "RAMPAGES_ORBIT_"+std::to_string(i);}
bool triedBeacon=false;

void rememberObject(const char* key,Object obj){
 auto model=vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,obj);
 char data[96];
 snprintf(data,sizeof data,"%llX %llX %llX",(unsigned long long)obj.a,(unsigned long long)obj.b,(unsigned long long)model);
 SetEnvironmentVariableA(key,data);
}
void removeBeacon(){
 for(int i=0;i<orbitCount;i++){
   deleteEntity(orbit[i]);SetEnvironmentVariableA(orbKey(i).c_str(),nullptr);
 }
 orbCount=0;nextOrb=0;
 deleteEntity(beacon);
 SetEnvironmentVariableA(beaconKey,nullptr);
 triedBeacon=false;
}
void removePickup(){
 removeBeacon();
 deleteEntity(pickup);
 SetEnvironmentVariableA(pickupKey,nullptr);
}
void recoverPickup(){
 for(int i=-2;i<orbitCount;i++){
   auto name=orbKey(i);
   const char* key=i==-2?pickupKey:i==-1?beaconKey:name.c_str();
   char data[96]{};
   unsigned long long a=0,b=0,model=0;
   if(GetEnvironmentVariableA(key,data,sizeof data) &&
      sscanf_s(data,"%llx %llx %llx",&a,&b,&model)==3){
     Object old{a,b};
     if(model && DOES_ENTITY_EXIST(old) && ENTITY::IS_ENTITY_AN_OBJECT(old) &&
        vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,old)==model) deleteEntity(old);
   }
   SetEnvironmentVariableA(key,nullptr);
 }
}
struct Bounds {Vector3 center;float w,d,h;};
Bounds dimensions(uint64_t key){
 alignas(16) float lo[8]{},hi[8]{};
 if(nativeExists(0x2FAB58182347222Aull))
   vh::invoke<void>(0x2FAB58182347222Aull,key,reinterpret_cast<Any>(lo),reinterpret_cast<Any>(hi));
 return {{-haloShift(lo[0],hi[0]),-haloShift(lo[1],hi[1]),-haloShift(lo[2],hi[2])},
          hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2]};
}
void prepareWrap(Object obj){
 SET_ENTITY_AS_MISSION_ENTITY(obj,TRUE,TRUE);
 ENTITY::SET_ENTITY_COLLISION(obj,FALSE,FALSE,FALSE);
 FREEZE_ENTITY_POSITION(obj,TRUE);
 SET_ENTITY_VISIBLE(obj,TRUE);
}
Vector3 shellCenter{};
void nativeBeacon(Vector3 anchor,float angle,bool completed,bool gold){
 if(!pickup.valid()) return;
 anchor.x+=skullCenter.x*cosf(angle)-skullCenter.y*sinf(angle);
 anchor.y+=skullCenter.x*sinf(angle)+skullCenter.y*cosf(angle);
 anchor.z+=skullCenter.z;
 if(wrapMode==0 && !triedBeacon){
   triedBeacon=true;
   for(auto name:{"prop_am_orn_crystal_ball_01a","prop_am_orn_crystal_ball_01b","prop_am_ld_ufo_crystal_ball_01a"}){
     auto key=modelKey(name);
     auto b=dimensions(key);
     if(b.w>0 && !shellFits(b.w,b.d,b.h,skullSize)) continue;
     Object obj{};
     if(!spawnObject(key,anchor,&obj) || !DOES_ENTITY_EXIST(obj)) continue;
     prepareWrap(obj);
     b=dimensions(key);
     if(!shellFits(b.w,b.d,b.h,skullSize)){deleteEntity(obj);continue;}
     beacon=obj;shellCenter=b.center;
     ENTITY::SET_ENTITY_ROTATION(beacon,{0.f,0.f,0.f},2,FALSE);
     ENTITY::SET_ENTITY_ALPHA(beacon,102,FALSE);
     rememberObject(beaconKey,beacon);
     logLine(name);break;
   }
   if(!beacon.valid()){wrapMode=1;logLine("Rampages: no matching crystal shell, using spiral");}
 }
 if(wrapMode==0 && DOES_ENTITY_EXIST(beacon)){
   anchor.x-=shellCenter.x;anchor.y-=shellCenter.y;anchor.z-=shellCenter.z;
   ENTITY::SET_ENTITY_COORDS_NO_OFFSET(beacon,anchor,FALSE,FALSE,FALSE,0.f);
   return;
 }
 if(wrapMode!=1) return;
 float r=skullSize*.66f+.09f;
 for(int i=0;i<orbitCount;i++){
   float f=float(i)/float(orbitCount-1);
   float a=-angle+f*7.8f;
   Vector3 point=anchor;
   point.x+=r*cosf(a);point.y+=r*sinf(a);point.z+=(f-.5f)*r*1.65f;
   if(i==orbCount && unsigned(MISC::GET_GAME_TIMER())>=nextOrb){
     Object obj{};
     auto key=modelKey(gold?"le_led_diode_02_yellow":completed?"le_led_diode_02_green":"le_led_diode_02_red");
     if(spawnObject(key,point,&obj) && DOES_ENTITY_EXIST(obj)){
       prepareWrap(obj);
       auto b=dimensions(key);
       if(b.w>.13f || b.d>.13f || b.h>.13f){deleteEntity(obj);orbCount=orbitCount;logLine("Rampages: LED too large");break;}
       orbit[i]=obj;
       rememberObject(orbKey(i).c_str(),obj);
       ++orbCount;
     }else orbCount=orbitCount;
     nextOrb=unsigned(MISC::GET_GAME_TIMER())+120;
   }
   if(orbit[i].valid() && DOES_ENTITY_EXIST(orbit[i]))
     ENTITY::SET_ENTITY_COORDS_NO_OFFSET(orbit[i],point,FALSE,FALSE,FALSE,0.f);
   if((gold || i%3==0) && nativeExists(0xF206D80B2D261FB3ull))
     GRAPHICS::DRAW_LIGHT_WITH_RANGE(point,gold?255:completed?20:255,gold?182:completed?240:22,gold?15:completed?195:135,.52f,140.f);
 }
}
int preferred=1;
unsigned visibilityAt=0;
void createPickup(Vector3 anchor){
 static constexpr const char* props[]={"prop_am_pu_ammo_box_assault_01a","prop_am_orn_skull_01a","prop_am_orn_skull_02a"};

 bool loaded=false;
 for(int k=0;k<3;k++){
   int index=(preferred+k)%3;
   Object candidate{};
   logLine(props[index]);
   if(spawnObject(modelKey(props[index]),anchor,&candidate) && DOES_ENTITY_EXIST(candidate)){
     preferred=index;
     pickup=candidate;
     loaded=true;
     char msg[128];snprintf(msg,sizeof msg,"Rampages: pickup model %s",props[index]);logLine(msg);
     break;
   }
 }
 if(!loaded){logLine("Rampages: pickup models unavailable");return;}
 SET_ENTITY_AS_MISSION_ENTITY(pickup,TRUE,TRUE);
 ENTITY::SET_ENTITY_COLLISION(pickup,FALSE,FALSE,FALSE);
 FREEZE_ENTITY_POSITION(pickup,TRUE);
 SET_ENTITY_VISIBLE(pickup,TRUE);
 auto bounds=dimensions(modelKey(props[preferred]));
 skullCenter=bounds.center;
 float size=std::max(bounds.w,std::max(bounds.d,bounds.h));
 skullSize=size>.05f && size<1.f?size:.26f;
 rememberObject(pickupKey,pickup);
 visibilityAt=unsigned(MISC::GET_GAME_TIMER());
 logLine(nativeExists(0xF206D80B2D261FB3ull)?"Rampages: pickup lights available":"Rampages: pickup lights unavailable");
}
int failedSpawns=0,modelSequence=0;
int active=-1,nearby=-1,score=0,serial=0;
int blips[countSites]{};
Site locations[countSites];
float height[countSites]{};
float floorZ[countSites]{};
unsigned probeAt[countSites]{};
void setHeight(int i,float z){
 height[i]=z;
 if(blips[i] && DOES_BLIP_EXIST(blips[i]) && nativeExists(0x1DC2B631B0098B0Aull))
   HUD::SET_BLIP_COORDS(blips[i],{locations[i].x,locations[i].y,z});
}
unsigned startTime,lastSpawn,lastScan;
int statsSite=-1,lastReported=-1;
int panelSite=-1,nextPanel=-1,edgeMeters=0;
bool panelStats=false,nextStats=false;
ULONGLONG statsUntil=0;
Hash oldGun;
bool borrowed;
volatile LONG key,statsEnabled;
unsigned now(){return unsigned(MISC::GET_GAME_TIMER());}
bool exists(Entity e){return e.valid() && DOES_ENTITY_EXIST(e);}
void scanCars(Ped p){
 // Managed entity array layout from Kerosene game.cpp, build 1794606036.
 alignas(16) Any result[8]{};
 PED::GET_PED_NEARBY_VEHICLES(p,reinterpret_cast<Any>(result));
 uint64_t base=result[0],n=0;
 if(!base || !wallet::peek(base+16,&n,8) || !n || n>512) return;
 Entity list[512];
 if(!wallet::peek(base+40,list,n*sizeof(Entity))) return;
 for(unsigned i=0;i<n;i++){
   Entity e=list[i];
   if(!exists(e)||!ENTITY::IS_ENTITY_A_VEHICLE(e)||IS_ENTITY_DEAD(e)) continue;
   if(std::none_of(cars.begin(),cars.end(),[&](Target t){return t.id==e;}))
     cars.push_back({e});
 }
}
void vehicles(Ped p){
 if(now()-lastScan>=200){lastScan=now();scanCars(p);}
 for(auto it=cars.begin();it!=cars.end();){
   Entity e=it->id;
   if(exists(e)){
     it->hit|=ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,p,TRUE,FALSE)!=FALSE;
     if(!IS_ENTITY_DEAD(e)){++it;continue;}
     if(it->hit) ++score;
   }
   it=cars.erase(it);
 }
}
#include "credit.h"
struct SpawnState {
 unsigned created; bool armed;
 int hp=0;
 bool hit=false, pending=false;
 unsigned hitAt=0, deadAt=0;
 Ped source{};
 Hash cause=0;
 unsigned checked=0,lastEngaged=0,redirects=0,lastOrder=0;
 bool retiring=false,damageSeen=false,credited=false,reportedStop=false;
 MeleeFinish melee{};
};
#include "roster.h"
Roster<Ped> roster;
constexpr char rosterKey[]="RAMPAGES_OWNED_NPCS_V10";
unsigned lastSweep=0;
void rememberRoster(){
 auto s=roster.encode();
 if(!SetEnvironmentVariableA(rosterKey,s.empty()?nullptr:s.c_str()) && !s.empty())
    logLine("Rampages: could not persist NPC handles for reload");
}
void recoverRoster(){
 char data[16384]{};
 auto len=GetEnvironmentVariableA(rosterKey,data,sizeof data);
 if(len && len<sizeof data) roster.recover(data,now());
}
void cleanRoster(bool immediate=false){
 if(roster.records.empty()) return;
 unsigned t=now();
 if(!immediate && t-lastSweep<300) return;
 lastSweep=t;
 bool changed=roster.sweep(t,[](const Roster<Ped>::Entry& entry){
   Ped e=entry.ped;
   if(!exists(e) || !IS_ENTITY_A_PED(e) || IS_PED_A_PLAYER(e) || e==PLAYER::PLAYER_PED_ID()) return true;
   // GET_ENTITY_MODEL returns a 64-bit key in this game.
   auto actual=vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,e);
   if(!actual) return false;
   if(actual!=entry.model) return true;
   SET_ENTITY_AS_MISSION_ENTITY(e,TRUE,TRUE);
   if(!IS_ENTITY_DEAD(e)){
     SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(e,TRUE);
     PED::SET_PED_KEEP_TASK(e,FALSE);
     CLEAR_PED_TASKS_IMMEDIATELY(e,TRUE,TRUE);
     FREEZE_ENTITY_POSITION(e,TRUE);
   }
   alignas(16) Ped ref=e;
   DELETE_PED(reinterpret_cast<Any>(&ref));
   if(exists(e)){
     ref=e;
     DELETE_ENTITY(reinterpret_cast<Any>(&ref));
   }
   return !exists(e);
 });
 if(changed) rememberRoster();
}
void retainBody(Ped& e){
 roster.retire(e,now(),30000);
 e={};
}
SpawnState spawnState[5]{};
bool visibleTarget(Ped e){
 if(!ENTITY::IS_ENTITY_VISIBLE(e)) SET_ENTITY_VISIBLE(e,TRUE);
 static const bool canCheck=nativeExists(0x273014C35F437051ull)!=FALSE;
 return ENTITY::IS_ENTITY_VISIBLE(e) && (!canCheck || PED::IS_PED_READY_TO_RENDER(e));
}
unsigned nextWaveLog=0,lastReplacement=0;
// Apply only to our mission NPCs. Keep normal damage and knockdown behavior.
void engageTarget(Ped e,Ped p,SpawnState& state){
 SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(e,TRUE);
 PED::SET_PED_COMBAT_ATTRIBUTES(e,7,TRUE);   // AlwaysFight
 PED::SET_PED_COMBAT_ATTRIBUTES(e,8,FALSE);  // AlwaysFlee
 PED::SET_PED_COMBAT_ATTRIBUTES(e,15,FALSE); // CanBeOverwhelmed
 PED::SET_PED_COMBAT_ATTRIBUTES(e,36,TRUE);  // DisableAllRandomsFlee
 PED::SET_PED_KEEP_TASK(e,TRUE);
 TASK_COMBAT_PED(e,p,0,16,0,0);
 state.lastOrder=now();
}
bool loadingGang=false;
bool observeTarget(Ped e,Ped p,SpawnState& state,unsigned t,bool dead,Hash assigned){
 if(state.credited)return true;
 const int hp=GET_ENTITY_HEALTH(e);
 static const bool canKO=nativeExists(0x153112DE9E89808Cull)!=FALSE;
 static const bool canTask=nativeExists(0x79CD772A880E4147ull)!=FALSE;
 static const bool canWrithe=nativeExists(0xD91829BF21492ADEull)!=FALSE;
 static const bool canFatal=nativeExists(0xA912A57F27C6BAF8ull)!=FALSE;
 static const bool canDying=nativeExists(0x7736AFC7CCE82124ull)!=FALSE;
 static const bool canTarget=nativeExists(0xED6802C6E75C1611ull)!=FALSE;
 const bool ko=!dead && canKO && PED::WAS_PED_KNOCKED_OUT(e);
 const int task=!dead && !ko && canTask?TASK::GET_SCRIPT_TASK_STATUS(e,0x4E4613B8u,FALSE):7;
 const bool writhe=!dead && canWrithe && TASK::IS_PED_IN_WRITHE(e);
 const bool fatal=!dead && canFatal && PED::IS_PED_FATALLY_INJURED(e);
 const bool dying=!dead && canDying && PED::IS_PED_DEAD_OR_DYING(e,FALSE);
 const bool damaged=ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,p,TRUE,TRUE) ||
                    ENTITY::HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY(e,p,TRUE,FALSE);
 const bool lost=hp<state.hp;
 if(damaged && (!state.damageSeen || lost || !state.hit) && currentWeapon(p)==assigned){
   state.hit=true;state.hitAt=t;
 }
 state.hp=hp;state.damageSeen=damaged;
 if(dead)return false; // Death attribution still checks source and weapon.
 const bool rising=IS_PED_GETTING_UP(e)!=FALSE;
 const bool targeted=canTarget && PED::GET_MELEE_TARGET_FOR_PED(p)==e;
 const bool finisher=state.melee.update(t,targeted,lost,hp,state.hit && t-state.hitAt<=550,
                                        IS_PED_RAGDOLL(e)!=FALSE,rising);
 const bool stopped=gangIncapacitated(false,ko,task,writhe,fatal,dying) || finisher;
 bool conflict=false;
 if(stopped && (fatal || dying) && !ko && task!=1 && !writhe){
   auto source=PED::GET_PED_SOURCE_OF_DEATH(e);
   auto cause=PED::GET_PED_CAUSE_OF_DEATH(e);
   conflict=(source.valid() && source!=p) || (cause && cause!=assigned);
 }
 state.credited=!conflict && creditKnockout(stopped,state.hit,t-state.hitAt,rising);
 if(state.credited && score<locations[active].goal)++score;
 if(state.credited || lost || (stopped && !state.reportedStop)){
   char line[240];
   snprintf(line,sizeof line,"Rampages: slot=%d hp=%d hit=%d age=%u KO=%d task=%d writhe=%d fatal=%d dying=%d melee=%d rising=%d conflict=%d score=%d %s",
     int(&state-spawnState),hp,state.hit,state.hit?t-state.hitAt:0,ko,task,writhe,fatal,dying,finisher,rising,conflict,score,
     state.credited?"credited":stopped?"awaiting attribution":"still active");
   logLine(line);
 }
 state.reportedStop=stopped;
 return state.credited;
}
// The gameplay fiber yields inside ViceHook loading calls. Watch existing
// targets in the sibling fiber during those gaps, leaving cleanup to gangWave.
void observeWhileLoading(unsigned elapsed){
 if(!loadingGang || elapsed>=config.limit() || !exists(owner) || IS_ENTITY_DEAD(owner))return;
 const auto& s=locations[active];
 for(auto eIndex=0;eIndex<5 && score<s.goal;++eIndex){
   auto& state=spawnState[eIndex];
   Ped e=foes[eIndex];
   if(!state.armed || state.retiring || state.credited || !exists(e))continue;
   observeTarget(e,owner,state,startTime+elapsed,IS_ENTITY_DEAD(e)!=FALSE,guns[s.gun].key);
 }
}
void gangWave(Ped p,int gang){
 int occupied=0,ready=0,waiting=0;
 const auto origin=GET_ENTITY_COORDS(p,FALSE);
 Ped* slot=nullptr;
 for(auto& e:foes){
   if(!exists(e)){if(e.valid()) roster.retire(e,now(),0);e={};slot=&e;continue;}
   auto& state=spawnState[&e-foes];
   ++occupied;
   if(state.retiring){++waiting;continue;}
   const unsigned t=now();
   const bool dead=IS_ENTITY_DEAD(e)!=FALSE;
   const Hash assigned=guns[sites[active].gun].key;
   if(observeTarget(e,p,state,t,dead,assigned)){
     // Retire the slot now so a later death cannot score a second time.
     roster.retire(e,t,4000);
     e={};slot=&e;
     continue;
   }
   if(dead){
     if(!state.pending){state.pending=true;state.deadAt=t;}
     auto src=PED::GET_PED_SOURCE_OF_DEATH(e);
     auto cause=PED::GET_PED_CAUSE_OF_DEATH(e);
     if(src.valid()) state.source=src;
     if(cause) state.cause=cause;
     auto credit=resolveKill(true,t-state.deadAt,state.source==p,state.source.valid() && state.source!=p,
       state.cause==assigned,state.cause!=0 && state.cause!=assigned,state.hit && state.deadAt-state.hitAt<=5000);
     if(credit==Credit::Wait) continue;
     if(credit==Credit::Award && score<locations[active].goal) ++score;
     char msg[160];
     snprintf(msg,sizeof msg,"Rampages: death %s, source=%s cause=%08X expected=%08X delay=%u",
       credit==Credit::Award?"credited":"excluded",state.source==p?"player":state.source.valid()?"other":"unknown",
       state.cause,assigned,t-state.deadAt);
     logLine(msg);
     retainBody(e);
     slot=&e;
     continue;
   }
   state.pending=false;state.source={};state.cause=0;
   if(state.armed){
     ++ready;
     if(!ENTITY::IS_ENTITY_VISIBLE(e)) SET_ENTITY_VISIBLE(e,TRUE);
     if(t-state.checked<1000) continue;
     state.checked=t;
     auto loc=GET_ENTITY_COORDS(e,FALSE);
     float d=hypotf(loc.x-origin.x,loc.y-origin.y);
     const bool seen=ENTITY::IS_ENTITY_ON_SCREEN(e)!=FALSE;
     const bool combat=PED::IS_PED_IN_COMBAT(e,p)!=FALSE;
     const bool down=IS_PED_RAGDOLL(e) || IS_PED_GETTING_UP(e);
     const bool recent=state.hit && t-state.hitAt<6000;
     const bool close=d<=(sites[active].gun==4?70.f:40.f) && fabsf(loc.z-origin.z)<8.f;
     const bool fleeing=PED::IS_PED_FLEEING(e)!=FALSE;
     if(!fleeing && (recent || (combat && close && (seen || PED::IS_PED_SHOOTING(e))))){
       state.lastEngaged=t;state.redirects=0;continue;
     }
     unsigned stalled=t-state.lastEngaged;
     auto action=waveAction(stalled,seen,down,recent,state.redirects);
     if(fleeing && action!=WaveAction::Replace){
       if(!redirectFlight(fleeing,down,t-state.lastOrder)) continue;
       action=WaveAction::Redirect;
       logLine("Rampages: redirecting fleeing target");
     }
     if(action==WaveAction::Replace && t-lastReplacement<1500) continue;
     if(action!=WaveAction::Keep){
       char msg[164];
       snprintf(msg,sizeof msg,"Rampages: %s slot=%d idle=%u distance=%.1f visible=%d combat=%d",
         action==WaveAction::Replace?"recycling":"redirecting",int(&e-foes),stalled,d,int(seen),int(combat));
       logLine(msg);
       if(action==WaveAction::Replace){
         // Hold the slot until cleanRoster has actually removed the ped.
         state.retiring=true;roster.retire(e,t,0);lastReplacement=t;
       }else{
         ++state.redirects;
         engageTarget(e,p,state);
       }
     }
     continue;
   }
   if(!visibleTarget(e)){
     if(now()-state.created>=3000 && !IS_PED_RAGDOLL(e) && !IS_PED_GETTING_UP(e) && !state.hit){
       logLine("Rampages: replacing unrendered spawn before combat");
       roster.retire(e,now(),0); e={};
       ++failedSpawns;
     }
     continue;
   }
   if(!state.armed && score<locations[active].goal){
     loadingGang=true;
     giveWeapon(e,guns[3].key);
     loadingGang=false;
     if(!exists(e) || !exists(p)) continue;
     SET_ENTITY_VISIBLE(e,TRUE);
     if(!visibleTarget(e) || IS_ENTITY_DEAD(e)) continue;
     state.armed=true;
     state.checked=state.lastEngaged=now();
     failedSpawns=0;
     engageTarget(e,p,state);
     logLine("Rampages: gang target visible and ready");
   }
 }
 if(now()-nextWaveLog>=5000){
   nextWaveLog=now();
   char msg[144];snprintf(msg,sizeof msg,"Rampages: wave slots=%d/5 ready=%d retiring=%d failed=%d score=%d",occupied,ready,waiting,failedSpawns,score);
   logLine(msg);
 }
 if(!needsSpawn(slot!=nullptr,score,locations[active].goal,now()-lastSpawn)) return;
 lastSpawn=now();
 Vector3 pos=origin;
 bool found=false;
 for(int probe=0;probe<groundAttempts;++probe){
   const float angle=2.39996f*float(++serial);
   const float radius=spawnRadius(sites[active].gun==4,probe);
   pos.x=origin.x+radius*cosf(angle);
   pos.y=origin.y+radius*sinf(angle);
   float z;
   if(!groundZAt(pos.x,pos.y,&z) || fabsf(z-origin.z)>5.f) continue;
   pos.z=z+.4f;
   found=true;
   break;
 }
 if(!found){
   if(++failedSpawns%5==1) logLine("Rampages: no suitable ground in six probes, retrying");
   return;
 }
 auto model=modelKey(std::string(++modelSequence%3?"g_m_m_":"g_f_m_")+models[gang]+"_00");
 spawnState[slot-foes]={};
 loadingGang=true;
 bool spawned=spawnPed(model,pos,0,slot);
 loadingGang=false;
 if(spawned&&exists(*slot)){
   auto actualKey=vh::invoke<uint64_t>(0x6DEF2C9A2589560Cull,*slot);
   roster.records.push_back({*slot,actualKey?actualKey:model});
   rememberRoster();
   SET_ENTITY_VISIBLE(*slot,TRUE);
   SET_ENTITY_AS_MISSION_ENTITY(*slot,TRUE,TRUE);
   SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(*slot,TRUE);
   spawnState[slot-foes]={now(),false,GET_ENTITY_HEALTH(*slot)};
   SET_PED_CAN_BE_TARGETED_WHEN_INJURED(*slot,TRUE);
 } else if(++failedSpawns%5==1){
   char msg[140];
   snprintf(msg,sizeof msg,"Rampages: %s spawn rejected model=%llX, retrying",sites[active].name,static_cast<unsigned long long>(model));
   logLine(msg);
 }
}
// Only older builds changed the player and dispatch flags.
constexpr const char* lawKey="RAMPAGES_RESTORE_WANTED_CAP";
bool hadPursuit=false,observedPursuit=false;
unsigned lastHeatScan=0;
int preparing=-1;
Ped preparingPed{};
int lastStars=-1;
int wantedScore(Ped p){
 static const bool supported=nativeExists(0xB7E09B7422A029FEull)!=FALSE;
 return supported?LAW::GET_WANTED_SCORE(p):0;
}

void logStars(Ped p,const char* stage){
 char msg[128];
 snprintf(msg,sizeof msg,"Rampages: %s stars=%d cap=%d score=%d",stage,PLAYER::GET_PLAYER_WANTED_LEVEL(p),GET_MAX_WANTED_LEVEL(),wantedScore(p));
 logLine(msg);
}
void recoverLegacyLaw(Ped p,int cap){
 _SET_DISABLE_PLAYER_WANTED_LEVEL(p,FALSE);
 SET_POLICE_IGNORE_PLAYER(p,FALSE);
 if(GET_MAX_WANTED_LEVEL()==0) SET_MAX_WANTED_LEVEL(cap>0?cap:5);
 if(nativeExists(0xB59B3DEC8EFBB72Bull)) LAW::_ENABLE_DISPATCH_LAW_2(p,TRUE);
 SetEnvironmentVariableA(lawKey,nullptr);
 logStars(p,"legacy police flags reset");
}
void clearRunHeat(Ped p){
 heat::cursor=0;
 if(!hadPursuit && observedPursuit && heat::session.valid) CLEAR_PLAYER_WANTED_LEVEL(p);
 int n=observedPursuit?heat::session.clearNew():0;
 char msg[100];snprintf(msg,sizeof msg,"Rampages: protected %d previous records, removed %d new",heat::session.count,n);logLine(msg);
}
void ensureMarker(int i);
bool nearEdge=false;
Hash pendingLoan=0;
unsigned loanAttempt=0;
void recoverLoan(Ped p){
 if(!pendingLoan) return;
 if(p!=owner){
   logLine("Rampages: loan cleanup unconfirmed");pendingLoan=0;return;
 }
 if(!exists(p)||IS_ENTITY_DEAD(p)||now()-loanAttempt<200) return;
 loanAttempt=now();
 if(currentWeapon(p)==pendingLoan){
   dropAndDeleteWeapon(p);
 }else if(WEAPON::HAS_PED_GOT_WEAPON(p,pendingLoan,0,FALSE)){
   if(IS_PED_IN_ANY_VEHICLE(p,TRUE,FALSE,FALSE)) return;
   SET_CURRENT_PED_WEAPON(p,pendingLoan,TRUE,0,FALSE,FALSE,0);
   return;
 }else{
   pendingLoan=0;
   logLine("Rampages: loan removed");
 }
 SET_CURRENT_PED_WEAPON(p,oldGun?oldGun:kUnarmedSpec,TRUE,0,FALSE,FALSE,0);
}
void serviceFrame(){
 auto p=PLAYER::PLAYER_PED_ID();

 recoverLoan(p);
 cleanRoster();
}
namespace targetTags {
struct Marker {Ped ped{};int id=0;unsigned retry=0;};
Marker markers[5]{};
template<class T> T hook(const char* name){
 return reinterpret_cast<T>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"),name));
}
using Add=int(*)(Entity,uint32_t);
using Remove=BOOL(*)(int);
using Poly=void(*)(const float*,int,uint32_t);
void clear(Marker& marker){
 static auto removeIcon=hook<Remove>("mapMarkerRemove");
 if(marker.id && removeIcon)removeIcon(marker.id);
 marker={};
}
void clearAll(){for(auto& marker:markers)clear(marker);}
void arrow(Ped e,Vector3 root){
 static const bool project=nativeExists(0x3374F13934AF2850ull)!=FALSE;
 static const bool occlusion=nativeExists(0x7B9BA9DBEBFE7717ull)!=FALSE;
 static const bool bones=nativeExists(0xBF1794B1E83F8039ull)&&nativeExists(0x41A551CEC0BD72F7ull);
 if(!project || !ENTITY::IS_ENTITY_VISIBLE(e) || !ENTITY::IS_ENTITY_ON_SCREEN(e) ||
    (occlusion && ENTITY::IS_ENTITY_OCCLUDED(e)))return;
 auto point=root;point.z+=1.18f;
 if(bones && PED::GET_PED_BONE_INDEX(e,0x796E)>=0){
   auto head=PED::GET_PED_BONE_COORDS(e,0x796E,Vector3{});
   if(head.z>root.z+.15f && head.z<root.z+2.f && hypotf(head.x-root.x,head.y-root.y)<1.5f){
     point=head;point.z+=.27f;
   }
 }
 alignas(16) float u[4]{},v[4]{};
 if(!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(point,Any(u),Any(v)))return;
 float x=u[0],y=v[0];
 if(!(x>.012f && x<.988f && y>.025f && y<.99f))return;
 static auto poly=hook<Poly>("drawPoly");
 if(poly){
   const float w=.012f/rampHud::aspect;
   float outer[]={x-w,y-.020f,x+w,y-.020f,x,y};
   float inner[]={x-w*.74f,y-.0178f,x+w*.74f,y-.0178f,x,y-.004f};
   poly(outer,3,0x190C21FF);poly(inner,3,rampHud::pink);
 }else drawText("v",x,y-.023f,.022f,rampHud::pink,1);
}
void update(unsigned t,bool drawArrows){
 static auto add=hook<Add>("mapMarkerAddForEntity");
 static auto removeIcon=hook<Remove>("mapMarkerRemove");
 if(!exists(owner)||IS_ENTITY_DEAD(owner)){clearAll();return;}
 const auto here=GET_ENTITY_COORDS(owner,FALSE);
 rampHud::viewport();
 for(int i=0;i<5;++i){
   auto& marker=markers[i];
   const auto& state=spawnState[i];
   auto e=foes[i];
   if(marker.ped!=e)clear(marker);
   if(!exists(e) || !rampHud::targetActive(state.armed,state.credited,state.pending,state.retiring,IS_ENTITY_DEAD(e)!=FALSE)){
     if(marker.ped.valid())clear(marker);
     continue;
   }
   if(!marker.id && add && removeIcon && (!marker.ped.valid() || t-marker.retry>=1000)){
     marker.ped=e;marker.retry=t;
     marker.id=add(e,joaat("blip_style_objective"));
     if(!marker.id)logLine("Rampages: target marker unavailable");
   }
   if(!drawArrows)continue;
   const auto at=GET_ENTITY_COORDS(e,FALSE);
   float dx=here.x-at.x,dy=here.y-at.y,dz=here.z-at.z;
   if(rampHud::targetNear(dx*dx+dy*dy+dz*dz))arrow(e,at);
 }
}
}

void finish(bool success,bool leftArea=false,const char* reason="You died."){
 int id=active;
 unsigned duration=now()-startTime;
 if(duration>=config.limit()) success=false;
 heat::cursor=0;
 targetTags::clearAll();
 stats.creditTargets(id,score);
 active=-1;
 roster.end(now());
 cleanRoster(true);
 if(exists(owner)){
   WEAPON::SET_PED_INFINITE_AMMO_CLIP(owner,FALSE);
   if(borrowed){
     pendingLoan=guns[sites[id].gun].key;
     loanAttempt=now()-200;
     recoverLoan(owner);
   }else if(!IS_ENTITY_DEAD(owner)) SET_CURRENT_PED_WEAPON(owner,oldGun?oldGun:kUnarmedSpec,TRUE,0,FALSE,FALSE,0);
 }
 for(auto& e:foes) e={};
 cars.clear();
 if(!success){
   std::string why=leftArea?"You left the rampage area.":duration>=config.limit()?"Time ran out.":reason;
   why+=save()?"|Walk through the skull to retry.":"|Progress could not be saved.";
   rampHud::note.set("RAMPAGE FAILED",why,4.5f,rampHud::alarm,locations[id].name,true);
   return;
 }
 clearRunHeat(owner);
 const bool firstClear=(ledger.mask&(1u<<id))==0;
 bool improved=stats.record(id,duration,config.limit());
 int pay=ledger.complete(id,config.step,config.bonus);
 stats.earned+=pay;
 int medal=stats.awardGold(ledger,id,duration,config.limit());
 bool goldFinale=medal && stats.allGold();
 if(pay || medal){blips[id]=0;ensureMarker(id);}
 int n=int(std::bitset<32>(ledger.mask).count());
 bool finale=firstClear && n==countSites;
 bool saved=save();
 bool hasGold=(stats.gold&(1u<<id))!=0;
 std::string body=goldFinale?"All 25 Gold medals earned!":medal?"Gold medal earned!":
    hasGold?"Gold already earned here.":config.seconds>60?"Replay for Gold in "+rampHud::timer(config.seconds-60)+" or less.":"Gold needs 60 seconds left.";
 if(finale) body+="|All 25 rampages complete!";
 body+="|"+rampHud::elapsed(duration)+(improved?"  /  New personal best":"  /  Finish time");
 if(!saved) body+="|Progress could not be saved.";
 else if(pay+medal) body+="|+$"+rampHud::number(pay+medal)+" pending in BuckMe";
 else body+="|Replay  /  No payout";
 if(goldFinale) body+="|$1,000,000 in Gold bonuses!";
 rampHud::note.set("RAMPAGE PASSED",body,(goldFinale||finale)?9.f:6.f,
    hasGold?rampHud::gold:rampHud::mint,std::to_string(n)+" / 25 CLEARED",true);
 if(goldFinale){
   if(!goldFanfare(pluginPath("Rampages-Gold.wav"))) PlaySoundW(L"SystemAsterisk",nullptr,SND_ALIAS|SND_ASYNC);
 }else if(finale) PlaySoundW(L"SystemAsterisk",nullptr,SND_ALIAS|SND_ASYNC);
}
void begin(Ped p,int id){
 if(pendingLoan){announce("Returning previous rampage equipment. Try again shortly.");return;}
 nearEdge=false;
 hadPursuit=PLAYER::GET_PLAYER_WANTED_LEVEL(p)>0 || wantedScore(p)>0;
 observedPursuit=false;
 lastStars=-1;
 Hash gun=guns[sites[id].gun].key;
 oldGun=currentWeapon(p);
 borrowed=!WEAPON::HAS_PED_GOT_WEAPON(p,gun,0,FALSE);
 if(borrowed && !giveWeapon(p,gun)){announce("Equipment unavailable. Try again.");return;}
 if(!exists(p)) return;

 lastHeatScan=now()-5000;
 edgeMeters=int(siteRadius(locations[id]));
 nextWaveLog=lastReplacement=now();
 owner=p;active=id;failedSpawns=modelSequence=score=serial=0;
 SET_CURRENT_PED_WEAPON(p,gun,TRUE,0,FALSE,FALSE,0);
 WEAPON::SET_PED_INFINITE_AMMO_CLIP(p,TRUE);
 startTime=lastSpawn=now();lastScan=startTime-200;
 lastReported=0;
 rampHud::note.until=0;
}
void run(Ped p){
 unsigned elapsed=now()-startTime;
 if(!exists(p)||IS_ENTITY_DEAD(p)||elapsed>=config.limit()){finish(false);return;}
 if(p!=owner){finish(false,false,"You switched characters.");return;}
 int currentStars=PLAYER::GET_PLAYER_WANTED_LEVEL(p);
 if(!observedPursuit && (currentStars>0 || wantedScore(p)>0)) observedPursuit=true;
 if(observedPursuit && !heat::cursor && heat::session.valid && (currentStars!=lastStars || now()-lastHeatScan>=5000)){
   lastHeatScan=now();heat::start(false);
 }
 heat::tick();
 if(currentStars!=lastStars){lastStars=currentStars;logStars(p,"active rampage");}
 auto s=locations[active]; auto gun=guns[s.gun];
 auto pos=GET_ENTITY_COORDS(p,FALSE);
 float distance=hypotf(pos.x-s.x,pos.y-s.y);
 if(outsideSite(s,distance)){
   logLine("Rampages: boundary crossed, ending run and returning loan");
   finish(false,true);return;
 }
 int remaining=int(ceilf(siteRadius(s)-distance));
 edgeMeters=remaining;
 if(remaining<=20) nearEdge=true;
 if(remaining>25) nearEdge=false;
 if(currentWeapon(p)!=gun.key){
   if(elapsed>4000 && !WEAPON::HAS_PED_GOT_WEAPON(p,gun.key,0,FALSE)){
     finish(false,false,"You lost the assigned weapon.");
     return;
   }
   PLAYER::DISABLE_PLAYER_FIRING(PLAYER::GET_PLAYER_INDEX(),TRUE);
   SET_CURRENT_PED_WEAPON(p,gun.key,TRUE,0,FALSE,FALSE,0);
 }
 WEAPON::SET_PED_INFINITE_AMMO_CLIP(p,TRUE);


 if(s.gang<0) vehicles(p); else gangWave(p,s.gang);
 if(score!=lastReported){
   char line[120];
   snprintf(line,sizeof line,"Rampages: %s score %d/%d after %u ms",s.name,score,s.goal,elapsed);
   logLine(line);
   lastReported=score;
 }

 if(score>=s.goal){
   if(!exists(p) || IS_ENTITY_DEAD(p) || now()-startTime>=config.limit()){finish(false);return;}
   auto endPos=GET_ENTITY_COORDS(p,FALSE);
   bool left=outsideSite(s,hypotf(endPos.x-s.x,endPos.y-s.y));
   finish(!left,left);
 }
}
// Insert unloads plugin globals while the game can retain coordinate blips.
// Process-local handles expire with VODKA. Only reuse our own matching site.
// Sample an expendable marker in one script tick. Never style the actual
// trophy with these colors, since they replace pause-map visibility.
trophy::Tint yellowSample(Vector3 at){
 static trophy::Tint result;
 static bool tried=false;
 if(tried) return result;
 tried=true;
 int probe=BLIP_ADD_FOR_COORDS(kVenueBlipStyle,at);
 if(!probe || probe==-1) return result;
 trophy::Snapshot samples[4]{};
 constexpr unsigned colors[]={0x291894ADu,0x2262B668u,0xB844AAAFu,0x60E40ABEu};
 bool valid=true;
 for(int j=0;j<4;j++){
   if(!_BLIP_ADD_STYLE(probe,colors[j]) || !gameHud::trophyColor(probe,samples[j],false)){
     valid=false;break;
   }
 }
 alignas(16) uint64_t ref[2]={uint64_t(probe),0};
 REMOVE_BLIP(reinterpret_cast<Any>(ref));
 if(valid) result=trophy::calibrate(samples[0],samples[1],samples[2],samples[3]);
 char text[120];snprintf(text,sizeof text,"Rampages: trophy palette sample index=%d mask=%08X",result.index,result.mask);logLine(text);
 return result;
}
void ensureMarker(int i){
 if(blips[i] && DOES_BLIP_EXIST(blips[i])) return;
 char keyName[80],value[32]{};
 snprintf(keyName,sizeof keyName,"RAMPAGES_%lu_SITE_%d",GetCurrentProcessId(),i);
 DWORD len=GetEnvironmentVariableA(keyName,value,sizeof value);
 int b=0;
 const auto& s=locations[i];
 if(len && len<sizeof value){
   int candidate=atoi(value);
   if(candidate>0 && DOES_BLIP_EXIST(candidate)){
     auto pos=HUD::GET_BLIP_COORDS(candidate);
     if(hypotf(pos.x-s.x,pos.y-s.y)<=101.f) b=candidate;
   }
 }
 const bool completed=(ledger.mask & (1u<<i))!=0;
 const bool gold=completed && (stats.gold&(1u<<i));
 static_assert(joaat("color_yellow")==trophy::yellow);
 constexpr auto layout=joaat("blip_style_temporary_vehicle");
 static_assert(layout==0x41B6ED57u);
 // Always create a venue. The vehicle layer alone loses pause-map visibility.
 // Refresh both states on reload so stale styles cannot mask the new colors.
 if(b){
   alignas(16) uint64_t ref[2]={uint64_t(b),0};
   REMOVE_BLIP(reinterpret_cast<Any>(ref));
   if(!DOES_BLIP_EXIST(b)) b=0;
 }
 bool reused=b!=0;
 if(!reused){
   b=BLIP_ADD_FOR_COORDS(kVenueBlipStyle,{s.x,s.y,height[i]});
   if(!b || b==-1) return;
   snprintf(value,sizeof value,"%d",b);
   if(!SetEnvironmentVariableA(keyName,value)) logLine("Rampages: could not retain marker handle");

 }
 if(reused && nativeExists(0x67B53D6E12269B48ull) && !MAP::_BLIP_SET_STYLE(b,kVenueBlipStyle)) logLine("Rampages: venue reset rejected");
 const auto palette=gold?yellowSample({s.x,s.y,height[i]}):trophy::Tint{};
 trophy::Snapshot original{};
 const bool sampled=gold && !reused && gameHud::trophyColor(b,original,false);
 const bool styled=_BLIP_ADD_STYLE(b,layout)!=FALSE;
 if(!styled) logLine("Rampages: map layout rejected");
 SET_BLIP_SPRITE(b,mapSprite(completed),FALSE);
 SET_BLIP_SCALE(b,completed ? 1.f : 1.15f);
 if(gold){
   bool colored=sampled && styled && gameHud::trophyColor(b,original,true,palette);
   logLine(colored?"Rampages: trophy instance color set to yellow":"Rampages: no unique trophy color field, retaining default");
 }
 gameHud::setBlipName(b,gold?"Rampage - Gold":completed?"Rampage - Completed":"Rampage");
 blips[i]=b;
 char line[144];
 snprintf(line,sizeof line,"Rampages: %s marker %d for %s",reused?"reused":"created",b,s.name);
 logLine(line);
}
void idle(Ped p,int press){
 static int cursor=0;
 ensureMarker(cursor);
 cursor=(cursor+1)%countSites;
 auto pos=GET_ENTITY_COORDS(p,FALSE);
 float d=150; int id=-1;
 for(int j=0;j<countSites;j++){
   float r=hypotf(pos.x-locations[j].x,pos.y-locations[j].y);
   if(r<d){d=r;id=j;}
 }
 if(preparing>=0){
   if(id!=preparing || p!=preparingPed || d>2.f || fabsf(pos.z-floorZ[id])>1.9f || IS_PED_IN_ANY_VEHICLE(p,TRUE,FALSE,FALSE)){
     preparing=-1;heat::cursor=0;gate={};
   }else{
     heat::tick();
     if(!heat::cursor){preparing=-1;removePickup();statsSite=-1;begin(p,id);}

     return;
   }
 }
 if(nearby!=id){
   statsSite=-1;

   removePickup();gate={};nearby=id;if(id>=0) probeAt[id]=0;
 }
 if(id<0) return;
 auto s=locations[id];
 // The map coordinates are approximate. Use ground the player has actually
 // reached and keep interaction independent of prop streaming and altitude.
 static int placed=-1;

 static unsigned attempt=0;
 if(placed!=id){
   placed=id;
   attempt=0;

 }
 bool onFoot=!IS_PED_IN_ANY_VEHICLE(p,TRUE,FALSE,FALSE);
 bool standing=onFoot && !ENTITY::IS_ENTITY_IN_AIR(p) && !PED::IS_PED_SWIMMING(p);
 static int hinted=-1;
 const float fromStart=hypotf(pos.x-sites[id].x,pos.y-sites[id].y);
 if(standing && press=='G' && d<=25.f && fromStart>25.f){
   announce("Stay within 25 m of the original pickup.");return;
 }
 if(standing && reachableMove(d,fromStart,onFoot)){
   if(press=='G'){
     for(int j=0;j<countSites;j++){
       if(j!=id && hypotf(pos.x-locations[j].x,pos.y-locations[j].y)<=30.f){
         announce("Too close to another skull.");return;
       }
     }
     removePickup();gate={};
     locations[id].x=pos.x;locations[id].y=pos.y;probeAt[id]=0;

     s=locations[id];attempt=0;statsSite=-1;d=0;press=0;
   }else if(!inStartZone(d,!onFoot) && hinted!=id && !rampHud::note.visible()){
     hinted=id;
     rampHud::note.set(s.name,"Blocked pickup? Press G to move it here.",3.f,rampHud::pink,"PICKUP");
   }
 }
 if(d>45.f){
   if(pickup.valid()) removePickup();
   statsSite=-1;gate={};attempt=0;probeAt[id]=0;return;
 }
 const bool completed=(ledger.mask&(1u<<id))!=0;
 // Probe from the player's layer, even when the pickup is already streamed.
 static bool previousStanding=false;
 const bool refresh=!probeAt[id] || previousStanding!=standing || now()-probeAt[id]>=(standing && d<15.f?150u:600u);
 previousStanding=standing;
 if(refresh){
   float feet=pos.z,local=0,surface=0;
   if(groundZAt(pos.x,pos.y,&local,pos.z+.35f) && local>=pos.z-(standing?1.35f:3.f) && local<=pos.z+.15f) feet=local;
   bool found=groundZAt(s.x,s.y,&surface,feet+1.35f);
   float floor=pickupFloor(feet,surface,d,found);
   if(!probeAt[id] || fabsf(floor-floorZ[id])>.10f){
     floorZ[id]=floor;
     setHeight(id,floor+pickupLift);
   }
   probeAt[id]=now();
 }

 Vector3 anchor{s.x,s.y,height[id]};
 if(!exists(pickup) && (!attempt || now()-attempt>=12000)){
   attempt=now();
   char line[140];
   snprintf(line,sizeof line,"Rampages: %s pickup distance=%.1f playerZ=%.2f anchorZ=%.2f",s.name,d,pos.z,anchor.z);
   logLine(line);
   createPickup(anchor);
   if(exists(pickup)) ENTITY::SET_ENTITY_COORDS_NO_OFFSET(pickup,anchor,FALSE,FALSE,FALSE,0.f);
 }
 const float yaw=pickupYaw(now());
 const float angle=yaw*.01745329252f;
 const float pulse=.5f+.5f*sinf(angle*2.f);
 if(exists(pickup)){
   if(refresh){
     auto actual=GET_ENTITY_COORDS(pickup,FALSE);
     if(!ENTITY::IS_ENTITY_VISIBLE(pickup)) SET_ENTITY_VISIBLE(pickup,TRUE);
     if(visibilityAt && now()-visibilityAt>=700){
       char info[160];
       snprintf(info,sizeof info,"Rampages: pickup visible=%d actualZ=%.2f targetZ=%.2f",int(ENTITY::IS_ENTITY_VISIBLE(pickup)),actual.z,anchor.z);
       logLine(info);visibilityAt=0;
     }
     if(fabsf(actual.z-anchor.z)>.10f || hypotf(actual.x-anchor.x,actual.y-anchor.y)>.25f)
       ENTITY::SET_ENTITY_COORDS_NO_OFFSET(pickup,anchor,FALSE,FALSE,FALSE,0.f);
   }
   if(wrapMode!=2 && nativeExists(0x9CD391093154AB0Bull))
     OBJECT::SET_OBJECT_GLOW_IN_SAME_TEAM(pickup,.72f+.28f*pulse);
   if(nativeExists(0x0121BBE16337CEB2ull))
     ENTITY::SET_ENTITY_ROTATION(pickup,{0.f,0.f,yaw},2,FALSE);
   else ENTITY::SET_ENTITY_HEADING(pickup,yaw);
 }
 const bool gold=(stats.gold&(1u<<id))!=0;
 if(wrapMode!=2) nativeBeacon(anchor,angle,completed,gold);
 if(wrapMode!=2 && nativeExists(0xF206D80B2D261FB3ull)){
   int red=gold?255:completed?22:255,green=gold?182:completed?255:30,blue=gold?15:completed?205:125;
   Vector3 rim=anchor;
   auto camera=CAM::GET_GAMEPLAY_CAM_COORD();
   float toCam=std::max(.1f,hypotf(camera.x-anchor.x,camera.y-anchor.y));
   rim.x+=.32f*(camera.x-anchor.x)/toCam;
   rim.y+=.32f*(camera.y-anchor.y)/toCam;
   rim.z+=.18f;
   GRAPHICS::DRAW_LIGHT_WITH_RANGE(rim,red,green,blue,1.15f,210.f+90.f*pulse);
   if(d<25.f){
     Vector3 glow=anchor;
     glow.z-=.38f;
     GRAPHICS::DRAW_LIGHT_WITH_RANGE(glow,red,green,blue,2.6f,65.f+30.f*pulse);
   }
 }
 if(!inStartZone(d,!onFoot)){statsSite=-1;gate={};return;}
 const bool canShowStats=statsNear(d,fabsf(pos.z-floorZ[id]),standing);
 if(canShowStats) InterlockedExchange(&statsEnabled,1);
 if(rampHud::note.tag=="PICKUP") rampHud::note.until=0;
 if(!canShowStats || GetTickCount64()>=statsUntil) statsSite=-1;
 if(press=='T' && canShowStats && !(rampHud::note.visible() && rampHud::note.center)){
   statsSite=statsSite==id?-1:id;
   statsUntil=GetTickCount64()+7000;
   rampHud::note.until=0;
 }
 bool trigger=gate.enter(d,fabsf(pos.z-floorZ[id]),standing,press=='B'||pendingLoan!=0);
 if(press=='B'){
   statsSite=-1;
   if(dirty) save();
   if(ledger.bank && !ledger.sending) collect(); else reportBalance(true);
   return;
 }
 if(trigger && (!dirty || save())){
   preparing=id;preparingPed=p;attempt=0;
   heat::start(true);
   statsSite=-1;
   rampHud::note.until=0;
 }else{
   nextPanel=id;
   nextStats=canShowStats;
 }
}
// ViceHook clears its list every tick. Gameplay may yield for several ticks
// inside spawnPed, spawnObject, giveWeapon or a transfer. This sibling fiber
// runs on the same script thread and never waits inside a drawing pass.
static void HudMain(){
 logLine("Rampages v77: HUD fiber running");
 rampHud::GameplayView view;
 HudVisibility menus;

 for(;;){
   WAIT(0);
   const unsigned game=now();
   const bool menusClear=menus.gameplay();
   const bool visible=view.visible(game,GetTickCount64(),CAM::IS_SCREEN_FADED_IN()!=FALSE,
                                   (GetAsyncKeyState(VK_ESCAPE)&0x8000)!=0) && menusClear;
   if(active>=0){
     const auto& s=locations[active];
     unsigned elapsed=game-startTime;
     unsigned left=elapsed>=config.limit()?0:config.limit()-elapsed;
     observeWhileLoading(elapsed);
     if(s.gang>=0)targetTags::update(game,visible);
     if(!visible)continue;
     rampHud::live(s,guns[s.gun].name,left,score,edgeMeters,nearEdge);
   }else if(!visible)continue;
   else if(preparing>=0){
     rampHud::Panel panel(96,rampHud::pink);
     panel.tag("PREPARING");
     panel.text("Stay by the skull",18,55,23,rampHud::white);
   }else if(rampHud::note.visible()) rampHud::note.draw();
   else if(panelSite>=0){
     const int id=panelSite;
     const auto& s=locations[id];
     unsigned bit=1u<<id;
     rampHud::Anchor pin{};
     const rampHud::Anchor* placement=nullptr;
     static const bool project=nativeExists(0x3374F13934AF2850ull)!=FALSE;
     if(project){
       Vector3 point=exists(pickup)?GET_ENTITY_COORDS(pickup,FALSE):Vector3{s.x,s.y,height[id]};
       point.z+=.36f;
       alignas(16) float u[4]{},v[4]{};
       if(!GRAPHICS::GET_SCREEN_COORD_FROM_WORLD_COORD(point,Any(u),Any(v)))continue;
       pin={u[0],v[0]};
       if(!pin.visible())continue;
       placement=&pin;
     }
     if(statsSite==id && panelStats) rampHud::totals(s,stats,id,placement);
     else rampHud::pickup(s,guns[s.gun].name,config.seconds,(ledger.mask&bit)!=0,
          (stats.gold&bit)!=0,(stats.paidGold&bit)!=0,stats.best[id],ledger.bank,ledger.sending,panelStats,placement);
   }
 }
}
static void ScriptMain(){
 config.read(pluginPath("Rampages.ini"));
 preferred=config.model;wrapMode=config.effect;
 if(modelKey("a_c_alligator_01")!=0xE16499EB1B7A6734ull){logLine("Rampages model hash mismatch");for(;;) WAIT(1000);}
 for(int i=0;i<countSites;i++){
   locations[i]=sites[i];locations[i].goal=config.goal(sites[i]);
   float z=0;
   height[i]=groundZAt(sites[i].x,sites[i].y,&z)?z+1.f:1.f;
 }
 recoverPickup();
 recoverRoster();
 cleanRoster(true);
 if(!load()){showNotification("Rampages save unavailable. Disabled to protect progress.");for(;;) WAIT(1000);}
 char value[4]{};
 int recover=GetEnvironmentVariableA(lawKey,value,sizeof value)==1 && value[0]>='1' && value[0]<='6' ? value[0]-'0' : 0;
 // Detect an in-process upgrade from a version that could leave suppression enabled.
 constexpr const char* migrated="RAMPAGES_V26_LAW_MIGRATED";
 char marker[80];
 snprintf(marker,sizeof marker,"RAMPAGES_%lu_SITE_0",GetCurrentProcessId());
 if(!GetEnvironmentVariableA(migrated,nullptr,0) && GetEnvironmentVariableA(marker,nullptr,0) && !recover) recover=5;
 SetEnvironmentVariableA(migrated,"1");
 logLine("Rampages v77");
 bool readOnce=true;
 for(;;){
   WAIT(0);
   InterlockedExchange(&statsEnabled,0);
   int press=InterlockedExchange(&key,0);
   auto p=PLAYER::PLAYER_PED_ID();
   if(readOnce && exists(p) && !IS_ENTITY_DEAD(p)){
     reportBalance(false);readOnce=false;
     rampHud::note.set("Rampages ready",ledger.sending?"Transfer unconfirmed. Claims paused.":"$"+rampHud::number(ledger.bank)+" pending in BuckMe",3.f,rampHud::pink,"V77");
   }
   if(recover && exists(p) && !IS_ENTITY_DEAD(p)){
     recoverLegacyLaw(p,recover);recover=0;
   }

   recoverLoan(p);
   cleanRoster();
   nextPanel=-1;nextStats=false;
   if(active>=0) run(p);
   else if(exists(p)&&!IS_ENTITY_DEAD(p)) idle(p,press);
   panelSite=nextPanel;panelStats=nextStats;
 }
}
static void OnKey(DWORD k,WORD,BYTE,BOOL,BOOL,BOOL was,BOOL up){
 if(!was&&!up&&(k=='B'||k=='G'||(k=='T' && InterlockedCompareExchange(&statsEnabled,0,0)))) InterlockedExchange(&key,LONG(k));
}
BOOL WINAPI DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_self = module;
        DisableThreadLibraryCalls(module);
        keyboardHandlerRegister(OnKey);
        scriptRegister(module, [](){
        // Some hosts start fibers before the native table is populated.
        // Bound the delay for hosts without this particular timer hash.
        for (int tries=0; tries<120 && !nativeExists(0x582C0998B0981713ull); ++tries)
            scriptWait(0);
        logLine("Rampages: runner preview entering ScriptMain");
        ScriptMain();
    });
        scriptRegister(module, [](){
        // Some hosts start fibers before the native table is populated.
        // Bound the delay for hosts without this particular timer hash.
        for (int tries=0; tries<120 && !nativeExists(0x582C0998B0981713ull); ++tries)
            scriptWait(0);
        logLine("Rampages: runner preview entering HudMain");
        HudMain();
    });
    } else if (reason == DLL_PROCESS_DETACH) {
        scriptUnregister(module);
        keyboardHandlerUnregister(OnKey);
    }
    return TRUE;
}
