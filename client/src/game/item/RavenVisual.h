#pragma once
#include <cstdint>
namespace RavenVisual {
bool Equipped(const void* character);
void UpdateControls();
void ReceiveProgress(const unsigned char* packet,int size);
const char* ProgressText();
const char* ItemProgressText(const void* item);
const char* ModeName(int skill);
const char* ModeDescription(int skill);
bool UseModeSkill(int skill);
void ReceiveMode(int casterSlot,int mode);
bool Perched(const void* character);
void ApplyPerchPose(void* character,void* model,float* bones);
void Render(std::intptr_t character);
void LightRay(int casterSlot,int targetSlot);
void Attack(int casterSlot,int targetSlot,int skill=57);
}
