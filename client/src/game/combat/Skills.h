#pragma once
// Skills.h — PacketHandler_0x19 (skill dispatch).
void __cdecl PacketHandler_0x19(BYTE* pkt, int len);
// Dedicated Plasma Storm renderer. Kept outside the legacy JOINT pool because
// the 0.97 JOINT layout lacks the 1.02 TexType/tile/render fields.
void __cdecl FenrirPlasmaRender97k();
float __cdecl FenrirSkillVisualProgress97k(const void* entity);
void __cdecl FenrirMountVisual97k(const void* owner, void* model, const void* matrices,
                                  int numBones, int helperItem);
// PacketHandler_0x16 no se declara: es código muerto (no es un port de
// 0x0042DB60). El port fiel esta inline en Net_Process.cpp, case 0x16.
// Ver la nota en Skills.cpp.
