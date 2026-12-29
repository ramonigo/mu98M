#pragma once
#include "User.h"

// Opt-in lab feature. Production remains unchanged without Custom/RavenMG.enabled.
namespace RavenMG {
constexpr int AttackSkill = 57;
constexpr int LightSkill = 58;
constexpr int RushSkill = 59;
constexpr int ReleaseSkill = 60;
constexpr bool IsSkill(int skill) { return skill>=AttackSkill && skill<=RushSkill; }
bool Enabled();
void Reset(int index);
void GainExperience(LPOBJ owner,int monsterLevel);
void ItemInfoRequest(LPOBJ owner,int slot);
bool Equipped(LPOBJ owner);
bool Command(LPOBJ owner, const char* message);
bool NpcTalk(LPOBJ npc,LPOBJ owner);
void Tick(LPOBJ owner);
void Control(LPOBJ owner,int mode,int target);
void OwnerAttack(LPOBJ owner,int target);
void Request(LPOBJ owner, int target, int skill=AttackSkill);
void Impact(LPOBJ owner, int target, int skill=AttackSkill);
void Release(LPOBJ owner, int target);
int Damage(LPOBJ owner, int defense, int skill=AttackSkill);
int HitRate(LPOBJ owner);
bool Mix(LPOBJ owner);
}
