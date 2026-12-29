#pragma once
#include <algorithm>
#include <cstdint>

namespace RavenRules {
constexpr int Range = 6;
constexpr int PetMaxLevel=50;
inline std::uint32_t ExperienceForLevel(int level) {
    const auto n=std::uint32_t(std::clamp(level,1,PetMaxLevel)-1);
    return n*n*n*1000u;
}
struct PetProgress {
    std::uint32_t experience=0;
    int Level() const {int level=1;while(level<PetMaxLevel && experience>=ExperienceForLevel(level+1)) ++level;return level;}
    void Gain(std::uint32_t amount) {
        experience=std::uint32_t(std::min<std::uint64_t>(std::uint64_t(experience)+amount,ExperienceForLevel(PetMaxLevel)));
    }
};
struct ControlState {
    int mode=0;unsigned automaticStep=0;
    void Select(int next) {if(mode!=next) automaticStep=0;mode=next;}
    int NextAttack(unsigned randomValue) {static const int skills[]={57,59,58};++automaticStep;return skills[randomValue%3];}
};
constexpr int LightRays=6;
inline int LightRayDamage(int base,int ray) {
    constexpr int percent[LightRays]={35,37,39,41,43,45};
    if(ray<0 || ray>=LightRays || base<=0) return 0;
    return int(std::clamp<std::int64_t>(std::int64_t(base)*percent[ray]/100,1,1000000));
}
constexpr unsigned CooldownMs = 1080;
constexpr int MixMoney = 1000000;
constexpr int MixChance = 60;
// Attack cadence only; does not accelerate flight or cut animation/recovery.
inline unsigned Cooldown(int agility,int skill) {
    const unsigned base=skill==59?3600:skill==58?2000:CooldownMs;
    const unsigned floor=skill==59?2700:skill==58?1440:675;
    const unsigned reduction=unsigned(std::clamp(agility,0,32000))/640;
    return std::max(floor,base*(100-reduction)/100);
}
inline bool InRange(int dx, int dy) { return dx*dx + dy*dy <= Range*Range; }
inline bool Ready(std::uint32_t now, std::uint32_t next) {
    return next == 0 || static_cast<std::int32_t>(now-next) >= 0;
}
inline int Damage(int energy, int level, int petLevel, int defense, int strength=0) {
    // Strength and Energy have equal weight; pet progression keeps a low flat floor.
    const std::int64_t power=6+std::clamp(level,1,400)/40+(std::int64_t(std::max(0,energy))+std::max(0,strength))/3;
    const int growth=100+2*(std::clamp(petLevel,1,PetMaxLevel)-1);
    return static_cast<int>(std::clamp<std::int64_t>(power*growth/100-std::max(0,defense)/2,1LL,1000000LL));
}
// Pet accuracy supports both MG builds without inheriting physical-weapon accuracy.
inline int HitRate(int energy,int level,int petLevel,int agility,int strength=0) {
    const std::int64_t rate=std::clamp(level,1,400)*5LL+(std::int64_t(std::max(0,energy))+std::max(0,strength))/5+
        std::clamp(petLevel,1,PetMaxLevel)*10+std::max(0,agility)/5;
    return int(std::clamp<std::int64_t>(rate,1,1000000));
}
inline bool Recipe(int spirit, int bless, int soul, int chaos, int creation, int other) {
    return spirit==1 && bless==2 && soul==2 && chaos==1 && creation==1 && other==0;
}
}
