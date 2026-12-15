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
