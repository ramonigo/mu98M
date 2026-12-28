#pragma once
#include "assets/data/ContentCatalog.h"
#include "game/item/ItemDefines.h"
#include "game/entity/EntityTypes.h"
#include "assets/model/ModelTypes.h"

// Appended from 1.02 Player actions 86..125. Never renumber vanilla actions.
namespace FenrirAnimation {
constexpr int Attack = 141, Skill = 153, Damage = 157;
constexpr int Run = 161, Stand = 173, Walk = 177, Count = 181;
inline bool Ready() {
    if (!Models) return false;
    return AsModel(Models + BMD_STRIDE * 390)->NumActions >= Count;
}
inline bool Mounted(const void* character) {
    return character && !AsCharacter(character)->SafeZone && IsMuZeusFenrirItem(gContentCatalog.GetModelItemType(
        gContentCatalog.EntityHelperModel(character)));
}
inline int Hands(const void* character) {
    const CHARACTER* c = AsCharacter(character);
    const bool right = c->Weapon[0].Type != -1;
    const bool left = c->Weapon[1].Type != -1;
    return right ? (left ? 1 : 2) : (left ? 3 : 0);
}
inline int RunAction(const void* character) {
    const CHARACTER* c = AsCharacter(character);
    const int baseClass = c->Class & 7;
    return Run + (baseClass == 3 ? 4 : baseClass == 2 ? 8 : 0) + Hands(c);
}
}
