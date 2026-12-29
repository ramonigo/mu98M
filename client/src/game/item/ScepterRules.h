#pragma once
#include <algorithm>
#include <cstdint>
// MU98M MG adaptation, shared by server and Windows/web tooltips. Index is section 2 sub-index.
namespace ScepterRules {
inline bool IsScepter(int sub) {return sub>=9 && sub<=14;}
inline int PetBonus(int sub,int level) {
    const int base[]={15,20,25,30,35,40};
    return IsScepter(sub)?base[sub-9]+2*std::clamp(level,0,15):0;
}
inline int MagicBonus(int sub,int level) {
    const int base[]={5,7,10,12,15,18};
    return IsScepter(sub)?base[sub-9]+std::clamp(level,0,15):0;
}
inline int Apply(int damage,int percent) {
    return int(std::clamp<std::int64_t>(std::int64_t(damage)*(100+std::clamp(percent,0,100))/100,1,1000000));
}
}
