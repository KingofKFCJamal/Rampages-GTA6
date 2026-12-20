#pragma once
enum class Credit { Wait, Award, Reject };
// Known conflicting evidence always overrides the missing-data fallback.
constexpr Credit resolveKill(bool dead, unsigned age, bool playerSource, bool otherSource,
                             bool matchingWeapon, bool otherWeapon, bool recentPlayerHit){
 if(!dead) return Credit::Wait;
 if(playerSource && matchingWeapon && !otherSource && !otherWeapon) return Credit::Award;
 if(age<1500) return Credit::Wait;
 if(otherSource || otherWeapon) return Credit::Reject;
 return recentPlayerHit && (playerSource || matchingWeapon) ? Credit::Award : Credit::Reject;
}
// A ragdoll, however long it lasts, never establishes a knockout.
constexpr bool creditKnockout(bool stopped,bool playerHit,unsigned age,bool recovering){
 return stopped && !recovering && playerHit && age<=5000;
}
constexpr bool gangIncapacitated(bool dead,bool confirmed,int taskStatus,bool writhing,bool fatal=false,bool dying=false){
 return !dead && (confirmed || taskStatus==1 || writhing || fatal || dying);
}
struct MeleeFinish {
 unsigned targetAt=0,blowAt=0,downAt=0;
 bool engaged=false,finishing=false,down=false;
 constexpr bool update(unsigned t,bool target,bool lost,int hp,bool hit,bool prone,bool rising){
   if(target){targetAt=t;engaged=true;}
   if(engaged && t-targetAt<=550 && hit && lost && hp>0 && hp<=20){
     finishing=true;blowAt=t;
   }
   if(hp<=0 || hp>20 || rising || t-blowAt>1800)finishing=false;
   if(!finishing || !prone){down=false;return false;}
   if(!down){down=true;downAt=t;}
   return t-downAt>=650;
 }
};
