#pragma once
struct Site { const char* name; float x,y; int gang,gun;
 static constexpr int gangGoals[]={20,18,15,12,10};
 int goal=gang<0?15:gangGoals[gun]; };
constexpr Site sites[] = {
 {"VCIA Hangar",-2147,-476,-1,5},
 {"VCIA Service Gate",-1896,-1555,-1,6},
 {"Leonida State Prison",-5045,1822,-1,7},
 {"Mile Zero Air Station",-6957,-6403,-1,5},
 {"Tequesta PD",-1253,-1412,-1,6},
 {"Downtown Parking",-913,-248,-1,7},
 {"Downtown Limit HQ",-887,-138,-1,8},
 {"Vice Beach PD",1495,400,-1,5},
 {"Ocean Beach",1628,130,-1,6},
 {"Rockridge",-1305,994,0,0},
 {"Crosstown",-699,1143,0,1},
 {"Grayson",-5756,6618,1,4},
 {"Ambrosia",-2698,4179,1,2},
 {"Capri",-6235,-763,2,3},
 {"Buckskin",-3634,746,2,1},
 {"Key Lento",-2152,-5219,3,2},
 {"Southwind",-6378,-6400,3,4},
 {"Lummox County",-3162,6973,4,0},
 {"Waning Sands",-304,4202,4,3},
 {"Salton",-1558,-65,5,1},
 {"Belville",-772,2841,5,2},
 {"Watson Bay",-4836,-3389,6,4},
 {"Hamlet",-3275,-2937,6,0},
 {"Port Gellhorn",-6214,4373,7,3},
 {"Buck Creek",-3315,8000,7,1}
};
constexpr int countSites=sizeof sites/sizeof sites[0];
constexpr int reward(int n){return 3000*n+(n==countSites?25000:0);}
constexpr bool validate(){
 int total=0, gangs[8]={};
 for(int i=0;i<countSites;i++){
   auto s=sites[i];
   if(s.gang>=8 || s.gang< -1 || s.gun<0 || s.gun>8 || (s.gang<0)!=(s.gun>=5) || s.goal<=0) return false;
   if(s.gang>=0) ++gangs[s.gang];
   total+=reward(i+1);
 }
 for(int n:gangs) if(n!=2) return false;
 return total==1000000 && countSites==25;
}
static_assert(validate());
struct Ledger {
 unsigned mask=0;
 int bank=0;
 bool sending=false;
 bool settle(int paid){
   if(!sending || paid<0 || paid>bank) return false;
   bank-=paid;
   sending=false;
   return true;
 }
 int complete(int id,int step=3000,int bonus=25000){
   unsigned bit=1u<<id;
   if(mask&bit) return 0;
   mask|=bit;
   int n=0;
   for(unsigned bits=mask;bits;bits>>=1) n+=bits&1;
   int pay=step*n+(n==countSites?bonus:0);
   bank+=pay;
   return pay;
 }
};
constexpr bool inStartZone(float distance,bool riding){
 return !riding && distance>=0 && distance<=5.f;
}
static_assert(!inStartZone(22.f*.3048f,false));
static_assert(inStartZone(5,false) && !inStartZone(5.01f,false) && !inStartZone(1,true));
// Markers stay at their site, even while the accessible crate is offset.
constexpr bool matchesSite(float dx,float dy){return dx*dx+dy*dy<=0.25f;}
static_assert(matchesSite(0,0) && matchesSite(.2f,.2f) && !matchesSite(1,0));
constexpr bool separateSites(){
 for(int i=0;i<countSites;i++) for(int j=0;j<i;j++){
   float x=sites[i].x-sites[j].x,y=sites[i].y-sites[j].y;
   if(x*x+y*y<=30.f*30.f) return false;
 }
 return true;
}
static_assert(separateSites());

constexpr float siteRadius(const Site& site){return site.gang<0?150.f:100.f;}
constexpr bool outsideSite(const Site& site,float meters){
 return meters>siteRadius(site);
}
constexpr bool reachableMove(float distance,float fromStart,bool onFoot){
 return onFoot && distance>=0 && distance<=25.f && fromStart>=0 && fromStart<=25.f;
}

constexpr unsigned heatTimes[]={0,1000,3000,6000,10000};
constexpr unsigned heatPasses=sizeof heatTimes/sizeof heatTimes[0];
constexpr bool cleanupAllowed(unsigned age,bool activeRun,bool fired){
 return !activeRun && age<15000 && !(age>=250 && fired);
}
constexpr bool retryPursuit(unsigned age){return age<=3500;}

enum class WaveAction { Keep, Redirect, Replace };
constexpr WaveAction waveAction(unsigned stalled,bool onScreen,bool vulnerable,bool recentlyHit,unsigned redirected){
 if(vulnerable || recentlyHit || stalled<3000) return WaveAction::Keep;
 if(!onScreen && stalled>=10000 && redirected>=1) return WaveAction::Replace;
 if(!redirected || (redirected==1 && stalled>=7000)) return WaveAction::Redirect;
 return WaveAction::Keep;
}

constexpr unsigned cleanupDelta(unsigned delta){return delta>250?0:delta;}
constexpr bool redirectFlight(bool fleeing,bool down,unsigned sinceOrder){
 return fleeing && !down && sinceOrder>=2000;
}

constexpr int groundAttempts=6;
constexpr float spawnRadius(bool longRange,int probe){
 constexpr float radii[]={19.f,16.f,22.f,14.f,18.f,12.f};
 return radii[probe]*(longRange?2.f:1.f);
}
constexpr bool needsSpawn(bool freeSlot,int score,int goal,unsigned since){
 return freeSlot && score<goal && since>=650;
}

constexpr unsigned mapSprite(bool completed){
 return completed ? 0xAD2B7E4Eu : 0x75AA4B2Eu;
}
struct PickupGate {
 bool armed=false;
 bool enter(float distance,float vertical,bool standing,bool busy){
   if(!standing || busy || vertical>1.9f){armed=false;return false;}
   if(distance>=2.f) armed=true;
   if(!armed || distance>1.f) return false;
   armed=false;
   return true;
 }
};

constexpr float pickupFloor(float feet,float surface,float distance,bool found){
 // Reject roofs, water below a walkway and floors above or below the approach.
 float tolerance=distance<4.f?.45f:1.25f;
 return found && surface>=feet-tolerance && surface<=feet+tolerance ? surface : feet;
}
constexpr float pickupLift=.80f;

constexpr float pickupYaw(unsigned ms){return float(ms%2400u)*.15f;}

constexpr float haloShift(float low,float high){
 return low>=-5.f && high<=5.f && low<=high ? -(low+high)*.5f : 0.f;
}

constexpr bool shellFits(float w,float d,float h,float skull){
 return w>=skull+.06f && d>=skull+.06f && h>=skull+.06f && w<=1.1f && d<=1.1f && h<=1.2f;
}
