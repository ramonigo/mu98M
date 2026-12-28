// Skills.cpp
// PacketHandler_0x19 @ 0x0042bca0  — skill/magic effect dispatch (889 lines)
// PacketHandler_0x16 @ 0x0042db60  — kill confirm + EXP gain (582 lines)
//
// Packet 0x19 format: [C1][len][0x19][skill_type][caster_hi][caster_lo][target_hi][target_lo][damage_hi][damage_lo]
// Packet 0x16 format: [C1][len][0x16][caster_hi][caster_lo][target_hi][target_lo][exp_bytes...]
//
// Layout de la entidad (CHARACTER / OBJECT): Entity/EntityTypes.h.
//   c->MonsterIndex (+0x2EB) es el tipo de Monster.txt (0xFF para el heroe):
//   el `!= 77` de mas abajo compara contra un TIPO, no contra la letra 'M'.
//   c->SkillSuccess (+0x301) es el bit 15 del target del paquete: el server
//   lo pone con `target[0] |= type * 0x80` (CSkillManager::GCSkillAttackSend)
//   e IDA 0x42BCA0 hace `Success = TargetKey >> 15`.
//
// Helper functions identified:
//   FUN_004742b0  = CreateTeleportBegin — canonical mapping; the port's `Entity_WeaponHit`
//                   helper has no verified FUN mapping.
//   SetPlayerBow (nombre real en IDA; el alias
//                   `Entity_ResetToWalk` es inventado del port).  Toma el
//                   PUNTERO a la entidad, no el indice.
//   SetPlayerMagic  = Entity_SelectTarget_Player — set caster's attack target to player entity
//   SetPlayerDie (per Entity/Character_Motion.cpp); the port's `Entity_TeleportEnd`
//                   helper has no verified FUN mapping.
//   FUN_004792c0  = CreatePoint (per Entity_LegacyTeleport.cpp); the port's `Entity_TeleportAnim`
//                   helper has no verified FUN mapping.
//   UIChatLogWindow_AddText  = UI_ShowExpGainOverlay — draws +EXP floating text on screen
//   FUN_00474310  = CreateTeleportEnd (per Entity_LegacyTeleport.cpp); the port's
//                   `Entity_MeleeAttackStart` helper has no verified FUN mapping.
//
// Skill type table (byte[3] in packet 0x19):
//   0x01 / 0x11  Arrow / basic ranged  — UI 0x3C, reset walk if mid-attack, select target
//   0x03         Same as 0x01 with extra anim reset check
//   0x06         Weapon sparkle only   — Entity_WeaponHit(caster)
//   0x0F         Melee + ranged hit    — Entity_WeaponHit(caster) + Entity_MeleeAttackStart(caster); UI 0x66
//   0x10         Magic (generic)       — if MonsterIndex != 77: UI 0x51, Entity_SelectTarget_Player
//   0x13         Skill anim 0x38       — UI 0x52
//   0x14         Skill anim 0x39       — UI 0x53
//   0x15         Skill anim 0x3A       — UI 0x54
//   0x17         Combo hit             — entity[+0x303]++, anim=0x3C or 0x29, UI 0x55
//   0x18 / 0x34  Cancel / reset        — Entity_ResetToWalk(caster)
//   0x1A..0x24   Magic variants        — same as 0x10 (MonsterIndex check)
//   0x2B         Skill anim 0x43
//   0x30 (48)    Greater Life (Swell Life) — efecto 1150/sub1 con owner sobre
//                el objetivo (aura dorada), target[+120]|=0x10, anim=63
//   0x31         Anim 0x40 or 0x41     — depends on World
//   0x33         Ice buff on target    — Particle 0xBE×2, target[+0x2BC_byte=0xBB]=0, target[+0x1E]|=0x20
//   0x37         Lightning buff        — Particle 0x4FA, UI 0x68, target[+0x1E]|=0x40
//   0x38         Skill anim 0x51       — UI 0x55
//
// Common tail (most cases jump here before return):
//   entity_caster[+0x2F5] = 1   // mark skill as active/landed

#include "stdafx.h"
#include "game/item/RavenVisual.h"
#include "Skills.h"
#include "assets/data/ContentCatalog.h"
#include "game/item/ItemDefines.h"
#include "game/item/FenrirAnimation.h"
#include "game/entity/EntityView.h"
#include <cstdarg>
extern "C" void DbgLogPublic(const char* msg);
static void FenrirLog(const char* format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    DbgLogPublic(buffer);
}


// Forward declarations for functions identified in decompilation
extern "C" void __cdecl CreateTeleportBegin(OBJECT* entity); // 0x004742b0
extern "C" void __cdecl CreateTeleportEnd(OBJECT* entity);   // 0x00474310
extern void Entity_ResetToWalk(intptr_t entity_ptr);             // 0x0042bc00 = SetPlayerBow — recibe PUNTERO
extern void Entity_TeleportEnd(intptr_t entity_idx);             // Legacy helper; no verified FUN mapping.
extern void UI_ShowExpGainOverlay(int amount);              // 0x00480620
extern void Entity_MeleeAttackStart(intptr_t entity_idx);        // Legacy helper; no verified FUN mapping.
extern int  Entity_FindById(int id);                        // 0x0045ac80 (Monster.cpp)
extern "C" void __cdecl DeleteEffect(int Type, intptr_t Owner, int iSubType);

// SetPlayerBow @ 0042BC00. It selects the bow/crossbow animation and keeps
// the walking variant when a path is active.
static void SetPlayerBow97k(BYTE* entity)
{
    if (!entity) return;
    const short leftType = AsCharacter(entity)->Weapon[1].Type;
    if ((leftType >= 528 && leftType < 535) || leftType == 545) {
        SetAction(AsObject(entity),
                     ((AsCharacter(entity)->Class & 7) != 2 || *(unsigned short *)&AsCharacter(entity)->Wing.Type == 0xFFFF) ? 46 : 48);
        return;
    }
    const short rightType = AsCharacter(entity)->Weapon[0].Type;
    if ((rightType >= 536 && rightType < 543) || rightType == 544) {
        SetAction(AsObject(entity),
                     ((AsCharacter(entity)->Class & 7) != 2 || *(unsigned short *)&AsCharacter(entity)->Wing.Type == 0xFFFF) ? 47 : 49);
    }
}

// Skills_PacketHandler @ 0042BCA0 LABEL_107/LABEL_98.  A broadcast only
// animates its remote caster; it does not invoke a target-selection helper and
// it never replays the local hero's cast animation.
static void AnimateRemoteSkillCaster97k(BYTE* caster)
{
    if (!caster || caster == (BYTE*)Hero)
        return;
    if (*(WORD*)(caster + 2) == 390)
        SetPlayerMagic(AsCharacter(caster));
    else
        SetPlayerAttack(AsCharacter(caster), 0, 0, 0);
    *(DWORD*)&((OBJECT*)(uintptr_t)(caster))->AnimationFrame = 0;
}

// External data
extern BYTE* g_EntityBase;   // DAT_07abf5d0  legacy alias (may be NULL)
extern BYTE* g_CharData;     // DAT_07cf1ffc

// g_EntityBase is never wired to the actual entity array — the real
// base lives in DAT_07abf5d0 (set by WinMain).
#define ENTITY(idx)  ((BYTE*)CharactersClient + (idx) * CHARACTER_STRIDE)
#define STRIDE       CHARACTER_STRIDE

// Fenrir (1.02): the original client uses a dedicated joint model for Plasma
// Storm.  The 0.97k renderer has no dispatcher for that newer joint, but its
// native lightning joint (1254) has the same chained-tail behaviour.  Reusing
// it keeps the old renderer stable while preserving the fan of coloured arcs.
static void TintJoint97k(void* joint, const float light[3])
{
    if (!joint) return;
    AsJoint(joint)->Light[0] = light[0];
    AsJoint(joint)->Light[1] = light[1];
    AsJoint(joint)->Light[2] = light[2];
}

static int FenrirItem97k(const BYTE* caster)
{
    const int model = gContentCatalog.EntityHelperModel(caster);
    const int item = gContentCatalog.GetModelItemType(model);
    return IsMuZeusFenrirItem(item) ? item : -1;
}

static void FenrirLight97k(int item, float light[3])
{
    // 13,37 red; 13,38 blue; 13,39 black/purple; 13,40 gold.
    if (item == GetItemIndex(13, 38)) {
        light[0] = 0.20f; light[1] = 0.65f; light[2] = 1.00f;
    } else if (item == GetItemIndex(13, 39)) {
        light[0] = 0.52f; light[1] = 0.18f; light[2] = 0.82f;
    } else if (item == GetItemIndex(13, 40)) {
        light[0] = 1.00f; light[1] = 0.78f; light[2] = 0.18f;
    } else {
        light[0] = 1.00f; light[1] = 0.22f; light[2] = 0.08f;
    }
}

// The 0.97 player skeleton has no Fenrir skill action.  Keep a short visual
// state outside the character action byte: the rider can stay in the mounted
// pose while Scene_ObjectUpdate plays action 4 from the original Fenrir BMD.
static DWORD s_FenrirSkillUntil97k[400] = { 0 };
static DWORD s_FenrirDischargeAfter97k[400] = { 0 };
static int s_FenrirPendingTarget97k[400] = {};
static WORD s_FenrirPendingKey97k[400] = {};
static float s_FenrirTargets97k[400][10][3] = {};
static int s_FenrirTargetEntities97k[400][10] = {};
static WORD s_FenrirTargetKeys97k[400][10] = {};
static int s_FenrirTargetCount97k[400] = {};
static DWORD s_FenrirCooldownUntil97k = 0;
static float s_FenrirMouth97k[400][3] = {};
static DWORD s_FenrirMouthTick97k[400] = {};

static DWORD FenrirCooldown97k()
{
    // Keep the client HUD on the same 6s -> 3s agility curve enforced by
    // the server. Stats above 32767 stay on the three-second hard floor.
    int agility = 0;
    if (CharacterAttribute)
        agility = (int)*(const WORD*)((const BYTE*)CharacterAttribute + 22);
    if (agility < 0) agility = 0;
    if (agility > 32767) agility = 32767;
    DWORD delay = 6000u - (DWORD)(((long long)agility * 3000LL) / 32767LL);
    return delay < 3000u ? 3000u : delay;
}

static void AddFenrirPlasmaBeam97k(const float source[3], const float target[3],
                                   float width, const float light[3])
{
    // Create the native thunder joint, then route it through the dedicated
    // Plasma Storm trajectory in MoveJoint. Generic subtype 0 curls around its
    // own angles and produced the circular knots seen in the recorded test.
    float angle[3] = {
        (float)(rand() % 360),
        0.0f,
        (float)(rand() % 360)
    };
    void* joint = Joint_Create(1254,
        const_cast<float*>(source), const_cast<float*>(target), angle,
        0, 0, width, -1, 0);
    if (!joint)
        return;
    AsJoint(joint)->SubType = 100;
    AsJoint(joint)->LifeTime = 20;
    TintJoint97k(joint, light);
}

void __cdecl FenrirPlasmaRender97k()
{
    // Plasma Storm now uses the regular joint pool and is rendered by
    // Joint_Render together with every other native 0.97k lightning effect.
}

DWORD __cdecl FenrirCooldownRemaining97k()
{
    const LONG remaining = (LONG)(s_FenrirCooldownUntil97k - Platform::GetTimer().Ticks());
    return remaining > 0 ? (DWORD)remaining : 0;
}

static int FenrirEntityIndex97k(const void* entity)
{
    const BYTE* const base = (const BYTE*)(uintptr_t)CharactersClient;
    const BYTE* const ptr = (const BYTE*)entity;
    if (!base || !ptr || ptr < base)
        return -1;
    const ptrdiff_t delta = ptr - base;
    if ((delta % STRIDE) != 0)
        return -1;
    const int index = (int)(delta / STRIDE);
    return (index >= 0 && index < 400) ? index : -1;
}

void __cdecl FenrirSkillVisualBegin97k(const void* entity)
{
    const int index = FenrirEntityIndex97k(entity);
    if (index >= 0 && !FenrirSkillVisualActive97k(entity)) {
        const DWORD now = Platform::GetTimer().Ticks();
        // The original attack clip is short. Cooldown and animation are
        // separate clocks: keep the 3-6s reuse gate, but let action 4 play at
        // its native speed and release Plasma Storm while the mouth is open.
        s_FenrirSkillUntil97k[index] = now + 1150;
        s_FenrirDischargeAfter97k[index] = now + 550;
        if (entity == (const void*)(uintptr_t)Hero) {
            // Start only after the server accepts the cast, keeping the HUD
            // and the authoritative server gate in sync for every class.
            s_FenrirCooldownUntil97k = now + FenrirCooldown97k();
        }
        FenrirLog("Fenrir: accepted cast entity=%d action=%d", index, AsObject(entity)->CurrentAction);
    }
}

bool __cdecl FenrirSkillVisualActive97k(const void* entity)
{
    const int index = FenrirEntityIndex97k(entity);
    return index >= 0 && (LONG)(s_FenrirSkillUntil97k[index] - Platform::GetTimer().Ticks()) > 0;
}

float __cdecl FenrirSkillVisualProgress97k(const void* entity)
{
    const int index = FenrirEntityIndex97k(entity);
    if (index < 0 || !FenrirSkillVisualActive97k(entity))
        return 0.0f;
    const LONG remaining = (LONG)(s_FenrirDischargeAfter97k[index] - Platform::GetTimer().Ticks());
    if (remaining <= 0)
        return 1.0f;
    float progress = 1.0f - (float)remaining / 550.0f;
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;
    return progress;
}

void __cdecl FenrirMountVisual97k(const void* owner, void* modelPtr,
                                  const void* matricesPtr, int numBones, int helperItem)
{
    const int index = FenrirEntityIndex97k(owner);
    BMD* model = AsModel(modelPtr);
    const BYTE* matrices = (const BYTE*)matricesPtr;
    if (index < 0 || !model || !matrices || numBones <= 14)
        return;

    // Bone 14 is the original 1.02 Fenrir head/muzzle emitter. Unlike the old
    // character-relative offset, this point follows every frame of action 4.
    float muzzleOffset[3] = { 0.0f, -12.0f, 2.0f };
    float mouth[3] = {};
    BMD_TransformPosition(model, (float*)(matrices + 14 * 48), muzzleOffset, mouth, 0);
    memcpy(s_FenrirMouth97k[index], mouth, sizeof(mouth));
    s_FenrirMouthTick97k[index] = Platform::GetTimer().Ticks();

    // The original 1.02 client does not grow a light sphere on the muzzle or
    // chest.  This hook only records bone 14; the original-style body thunder
    // and jaw sparks are emitted by Entity_Render where the mount is drawn.
    (void)helperItem;
}

static void SpawnFenrirPlasmaStorm97k(BYTE* caster, BYTE* primary, int casterIdx)
{
    static DWORD lastCast[400] = { 0 };
    const DWORD now = Platform::GetTimer().Ticks();
    if (!caster || !primary || casterIdx < 0 || casterIdx >= 400)
        return;
    // The server sends one hit packet per affected enemy. Render one storm,
    // not a complete duplicate for every enemy in the area.
    if (now - lastCast[casterIdx] < 250)
        return;
    lastCast[casterIdx] = now;

    const int item = FenrirItem97k(caster);
    if (item < 0)
        return;

    float light[3];
    FenrirLight97k(item, light);
    // Prefer the muzzle position captured from the rendered Fenrir skeleton.
    // Keep the rotated legacy offset only as a fallback for an off-screen mount.
    float source[3] = {};
    if (now - s_FenrirMouthTick97k[casterIdx] < 500) {
        memcpy(source, s_FenrirMouth97k[casterIdx], sizeof(source));
    } else {
        float localOffset[3] = { 0.0f, -140.0f, 130.0f };
        float sourceOffset[3] = {};
        float sourceMatrix[3][4] = {};
        AngleMatrix(AsObject(caster)->Angle, sourceMatrix);
        Vector_Rotate(localOffset, (float*)sourceMatrix, sourceOffset);
        for (int axis = 0; axis < 3; ++axis)
            source[axis] = AsObject(caster)->Position[axis] + sourceOffset[axis];
    }
    // The dedicated updater builds the jagged multi-segment path itself. One
    // joint per victim is enough; synthetic branches created detached loops.
    float wideLight[3] = {
        light[0] * 0.25f + 0.75f,
        light[1] * 0.25f + 0.60f,
        light[2] * 0.20f + 0.78f
    };
    int emitted = 0;
    for (int i = 0; i < s_FenrirTargetCount97k[casterIdx]; ++i) {
        const int targetIndex = s_FenrirTargetEntities97k[casterIdx][i];
        if (targetIndex < 0 || targetIndex >= 400) continue;
        BYTE* victim = ENTITY(targetIndex);
        if (!victim || !victim[0] || AsCharacter(victim)->Dead ||
            AsCharacter(victim)->Key != s_FenrirTargetKeys97k[casterIdx][i])
            continue;

        // Resolve the endpoint when the charge finishes. Following the old
        // cast-time snapshot made the storm strike an empty position after a
        // monster moved. Targets that left the six-tile area are omitted,
        // matching the server's impact-time validation.
        const float dx = AsObject(victim)->Position[0] - AsObject(caster)->Position[0];
        const float dy = AsObject(victim)->Position[1] - AsObject(caster)->Position[1];
        if (dx * dx + dy * dy > 360000.0f)
            continue;
        float targetPos[3] = {
            AsObject(victim)->Position[0],
            AsObject(victim)->Position[1],
            AsObject(victim)->Position[2] + 80.0f
        };
        // Original 1.02 Plasma Storm creates two passes, each with a broad
        // thunder trail and a bright inner trail. This is one spell made from
        // four layered joints, not the unrelated Fire Breath removed earlier.
        float coreLight[3] = {
            wideLight[0] * 0.20f + 0.80f,
            wideLight[1] * 0.20f + 0.78f,
            wideLight[2] * 0.15f + 0.85f
        };
        for (int pass = 0; pass < 2; ++pass) {
            AddFenrirPlasmaBeam97k(source, targetPos, 100.0f, wideLight);
            AddFenrirPlasmaBeam97k(source, targetPos, 80.0f, coreLight);
            emitted += 2;
        }
    }
    FenrirLog("Fenrir: discharge entity=%d layered-beams=%d frame=%.2f",
              casterIdx, emitted, AsObject(caster)->AnimationFrame);
}

void __cdecl FenrirSkillVisualTick97k(void* entity)
{
    const int index = FenrirEntityIndex97k(entity);
    if (index < 0 || !s_FenrirPendingTarget97k[index]) return;
    BYTE* caster = (BYTE*)entity;
    if (!FenrirSkillVisualActive97k(entity) || !FenrirAnimation::Mounted(entity)) {
        s_FenrirPendingTarget97k[index] = 0;
        return;
    }
    const DWORD now = Platform::GetTimer().Ticks();
    if ((LONG)(s_FenrirDischargeAfter97k[index] - now) > 0) {
        // The visible preparation is attached to the Fenrir bones. Discharge
        // happens during the native-speed bite, independently of cooldown.
        return;
    }
    BYTE* target = ENTITY(s_FenrirPendingTarget97k[index] - 1);
    s_FenrirPendingTarget97k[index] = 0;
    SpawnFenrirPlasmaStorm97k(caster, target, index);
}

// ============================================================
// PacketHandler_0x19  @ 0x0042bca0
// Server → Client: skill/magic effect
// Packet: [C1][len][19][skill_type][caster_hi][caster_lo][target_hi][target_lo][dmg_hi][dmg_lo]
// ============================================================
// NOTE: Lines 0–360 are the standard XOR handshake / ACK boilerplate shared with
//       0x1E and 0x12 — identical pattern, omitted here (see Net_Process.cpp).
//       Real logic begins at decompile offset ~360.
void PacketHandler_0x19(BYTE* pkt)
{
    // --- XOR ACK block (lines 0-360) omitted — see Net_Process.cpp boilerplate ---

    // Decode caster and target IDs
    int caster_raw  = (pkt[4] << 8) | pkt[5];
    int target_raw  = (pkt[6] << 8) | pkt[7];
    const int wire_skill_type = pkt[3];
    // The 0.97 client owns only 64 SkillAttribute entries. Keep 76 on the
    // network and dispatch, but map it to the compatible local queue slot so
    // no animation/UI code indexes past that table.
    const int skill_type = (wire_skill_type == 76) ? 49 : wire_skill_type;

    int caster_id   = caster_raw & 0x7FFF;
    int target_id   = target_raw & 0x7FFF;
    // Bit 15 del target = flag de EXITO del skill (ver la nota de +0x301 arriba).
    int skill_ok    = (target_raw >> 15) & 1;

    int caster_idx  = Entity_FindById(caster_id);
    int target_idx  = Entity_FindById(target_id);

    // Trace at the same point as IDA's LABEL_81, before queue state changes.
    if (skill_type == 3 || skill_type == 7) {
    }

    if (caster_idx < 0 || target_idx < 0 || caster_idx >= 400 || target_idx >= 400)
        return; // 0042BCA0 only enters its state/animation path with a resolved target.

    BYTE* caster = ENTITY(caster_idx);
    if (wire_skill_type>=61 && wire_skill_type<=64) { RavenVisual::ReceiveMode(caster_idx,wire_skill_type-61); return; }
    if (wire_skill_type>=57 && wire_skill_type<=59) { RavenVisual::Attack(caster_idx,target_idx,wire_skill_type); return; }
    if (wire_skill_type==60) { RavenVisual::LightRay(caster_idx,target_idx); return; }

    // IDA 0x42BCA0 L115: `AttackPlayer = Index` (el slot del CASTER), justo
    // tras resolver el target.  Lo lee ReceiveAttackDamage para orientar el
    // destello de bloqueo.
    AttackPlayer = caster_idx;

    // 0042BCA0 LABEL_81: before its per-skill animation switch, the original
    // records the received skill in the character's visual-effect queue.  The
    // per-frame MoveCharacter dispatcher consumes exactly c+770 once c+757
    // reaches its attack-frame limit; without this assignment it only sees
    // stale/zero data and therefore plays the pose without creating the spell
    // effect.
    // Plasma Storm has its own delayed visual path below. Mapping ID 76 to
    // local slot 49 here also queued Fire Breath, producing a complete second
    // skill before the storm. Do not feed Fenrir casts to the legacy queue.
    if (wire_skill_type != 76)
        AsCharacter(caster)->Skill = (BYTE)skill_type;

    AsCharacter(caster)->TargetCharacter = (short)target_idx;
    // IDA 0x42BCA0 escribe `sc->SkillSuccess = (TargetKey >> 15) != 0`, y el
    // server MuEmu pone ese bit justamente cuando el skill tuvo exito
    // (`pMsg.target[0] = SET_NUMBERHB(idx) | (type * 0x80)`). Lo consumen el aura
    // de Greater Defense (MoveCharacter case 27), el buff de Greater Damage
    // (case 28) y el congelamiento del Ice Arrow (0x33) y de Lightning (0x37).
    AsCharacter(caster)->SkillSuccess = (BYTE)(skill_ok != 0);

    if (skill_type == 3 || skill_type == 7) {
    }

    BYTE* target = (target_idx < 400) ? ENTITY(target_idx) : nullptr;

    // IDA: Skills_PacketHandler (0x0042BCA0).
    // DESVIACION (fix del DLL, Patchs.cpp 0x0042C417): omitir el giro cuando caster y objetivo son el mismo personaje.
    if (caster != target && target != nullptr &&
        skill_type != 6 && skill_type != 15 && AsObject(target)->Visible != 0) {
        AsCharacter(caster)->Object.Angle[2] = CreateAngle(
            AsCharacter(caster)->Object.Position[0], AsCharacter(caster)->Object.Position[1],
            AsObject(target)->Position[0], AsObject(target)->Position[1]);
    }

    // -------------------------------------------------------
    // Skill type dispatch
    // -------------------------------------------------------
    switch (wire_skill_type)
    {
    // IDA LABEL_107: these six projectile/magic IDs share the exact
    // SetPlayerMagic/SetPlayerAttack path before the common active tail.
    case 0x01:  // 1 Poison
    case 0x02:  // 2 Meteorite
    case 0x04:  // 4 Fire Ball
    case 0x07:  // 7 Ice
    case 0x0B:  // 11 Power Wave
    case 0x11:  // 17 Energy Ball
    {
        // UI event 0x3C = ranged hit indicator
        // FUN_00413900(0x3C, caster_idx) — UI dispatch
        //
        // No llamar acá a Entity_ResetToWalk: `LABEL_107` (0042BCA0 L178-184) solo
        // hace `SetPlayerMagic(sc)` para las entidades que no son el heroe; la llama
        // `SetPlayerBow` en los cases 0x18/0x34/0x33. (Además espera un PUNTERO de
        // entidad, no el índice.)
        AnimateRemoteSkillCaster97k(caster);
        goto common_tail;
    }

    case 0x03:  // 3 Lightning
    {
        // IDA plays sound 60, then interrupts the four hit/recoil actions on
        // the target before entering LABEL_107 (the shared magic path).
        PlayBuffer(60, 0, 0);
        if (target != nullptr) {
            const BYTE targetAction = AsObject(target)->CurrentAction;
            if (targetAction == 0x8B || targetAction == 0x8C ||
                targetAction == 0x85 || targetAction == 0x87) {
                SetPlayerStop(AsCharacter(target));
            }
        }
        AnimateRemoteSkillCaster97k(caster);
        goto common_tail;
    }

    case 0x06:  // 6 Teleport
    {
        // Unlike the other cases, IDA returns immediately after the
        // teleport-begin animation rather than marking the common skill tail.
        CreateTeleportBegin(AsObject(caster));
        return;
    }

    case 0x0F:  // 15 Teleport Party
    {
        if (target != nullptr)
            CreateTeleportBegin(AsObject(target));
        CreateTeleportEnd(AsObject(caster));
        // IDA 0x42BCA0 L198-201: `if (sc == Hero) Teleport = 0;`
        // (Teleport = 0x05826D14 = Teleport).  Faltaba: el flag quedaba
        // armado despues de terminar el teleport propio.
        if (caster == (BYTE*)Hero)
            Teleport = 0;
        PlayBuffer(102, AsObject(caster), 0);
        return;
    }

    case 0x10:  // 16 Mana Shield
    {
        // Case 0x10 enters LABEL_98 directly: remote magic animation, with
        // no magic-hit sound.  It is deliberately separate from 0x1A..0x24.
        AnimateRemoteSkillCaster97k(caster);
        goto common_tail;
    }

    case 0x1A:  // 26 Heal
    case 0x1B:  // 27 Greater Defense
    case 0x1C:  // 28 Greater Damage
    case 0x1E:  // 30 Summon Goblin
    case 0x1F:  // 31 Summon Stone Golem
    case 0x20:  // 32 Summon Assassin
    case 0x21:  // 33 Summon Elite Yeti
    case 0x22:  // 34 Summon Dark Knight
    case 0x23:  // 35 Summon Bali
    case 0x24:  // 36 Summon Soldier
    case 0x25:  // 37..40: invocaciones del orbe +7..+10 (Mu-Linux)
    case 0x26:
    case 0x27:
    case 0x28:
    {
        // 0042BCA0 first plays 81 unless the channel state is 77, then
        // enters LABEL_98 for the remote caster animation.
        if (AsCharacter(caster)->MonsterIndex != 77)
            PlayBuffer(81, 0, 0);

        // LABEL_98 applies this animation to remote casters only.
        if (caster != (BYTE*)Hero)
        {
            // FUN_00413900(0x51, caster_idx) — UI event 0x51 = magic hit
            AnimateRemoteSkillCaster97k(caster);
        }
        goto common_tail;
    }

    case 0x13:  // 19 Falling Slash
    {
        SetAction(AsObject(caster), skill_type + 37);
        PlayBuffer(82, 0, 0);
        goto common_tail;
    }

    case 0x14:  // 20 Lunge
    {
        SetAction(AsObject(caster), skill_type + 37);
        PlayBuffer(83, 0, 0);
        goto common_tail;
    }

    case 0x15:  // 21 Uppercut
    {
        SetAction(AsObject(caster), skill_type + 37);
        PlayBuffer(84, 0, 0);
        goto common_tail;
    }

    case 0x16:  // 22 Cyclone
    {
        // ReceiveMagic case 0x16: SetAction(sc, 0x16 + 37), then sound 85.
        SetAction(AsObject(caster), skill_type + 37);
        PlayBuffer(85, 0, 0);
        goto common_tail;
    }

    case 0x17:  // 23 Slash
    {
        // The alternating action is controlled by the caster-local counter
        // at +771, not by the current map/state.
        SetAction(AsObject(caster),
                     (AsCharacter(caster)->SwordCount & 1) ? 41 : skill_type + 37);
        AsCharacter(caster)->SwordCount += 1;
        PlayBuffer(85, 0, 0);
        goto common_tail;
    }

    case 0x18:  // 24 Triple Shot
    case 0x34:  // 52 Penetration
    {
        SetPlayerBow97k(caster);
        goto common_tail;
    }

    case 0x2B:  // 43 Death Stab
    {
        SetAction(AsObject(caster), 67);
        if (caster != (BYTE*)Hero && *(WORD *)&AsCharacter(caster)->Object.Type == 390)
            *(DWORD *)&AsCharacter(caster)->Object.AnimationFrame = 0;
        goto common_tail;
    }

    case 0x2F:  // 47 Impale
    {
        SetAction(AsObject(caster), 66);
        goto common_tail;
    }

    case 0x30:  // 48 Greater Life (Swell Life)
    {
        if (target != nullptr)
        {
            // Solo un buff NUEVO crea el efecto 1150/sub1; si ya estaba
            // bufado se refresca el flag y se conserva el efecto vivo.
            // Ese efecto es el que spawnea cada tick las particulas 1150/sub4
            // que se cuelgan de los huesos del personaje (MoveParticles).
            if ((*(DWORD*)(target + 120) & 0x10) != 0x10) {
                DeleteEffect(1150, (intptr_t)target, 1);
                CreateEffect(BITMAP_LIGHT, (float*)(target + 16),
                             (float*)(target + 28), (float*)(target + 232),
                             (float*)1, (float*)target, (float*)-1, nullptr, 0);
            }
            *(DWORD*)(target + 120) |= 0x10;
        }
        SetAction(AsObject(caster), 63);
        goto common_tail;
    }

    case 0x4C:  // 76 Plasma Storm (Fenrir, original 1.02N id)
    {
        if (FenrirItem97k(caster) >= 0 && target != nullptr) {
            if (!FenrirSkillVisualActive97k(caster)) {
                s_FenrirPendingTarget97k[caster_idx] = target_idx + 1;
                s_FenrirPendingKey97k[caster_idx] = AsCharacter(target)->Key;
                int& count = s_FenrirTargetCount97k[caster_idx];
                // Always register the selected target first. The previous
                // combined scan could leave the list empty in a single-monster
                // fight when its entity changed state during the hit packet.
                count = 1;
                for (int axis = 0; axis < 3; ++axis)
                    s_FenrirTargets97k[caster_idx][0][axis] = AsObject(target)->Position[axis];
                s_FenrirTargets97k[caster_idx][0][2] += 80.0f;
                s_FenrirTargetEntities97k[caster_idx][0] = target_idx;
                s_FenrirTargetKeys97k[caster_idx][0] = AsCharacter(target)->Key;
                // Snapshot nearby secondary monsters before damage packets can
                // kill/remove them.
                for (int n = 0; n < 400 && count < 10; ++n) {
                    BYTE* victim = ENTITY(n);
                    if (victim == caster || victim == target || !victim[0]) continue;
                    if (AsCharacter(victim)->Dead || EntityView(victim).Kind() != EntityView::MonsterKind) continue;
                    const float dx = AsObject(victim)->Position[0] - AsObject(caster)->Position[0];
                    const float dy = AsObject(victim)->Position[1] - AsObject(caster)->Position[1];
                    if (dx * dx + dy * dy > 360000.0f) continue;
                    for (int axis = 0; axis < 3; ++axis)
                        s_FenrirTargets97k[caster_idx][count][axis] = AsObject(victim)->Position[axis];
                    s_FenrirTargets97k[caster_idx][count++][2] += 80.0f;
                    s_FenrirTargetEntities97k[caster_idx][count - 1] = n;
                    s_FenrirTargetKeys97k[caster_idx][count - 1] = AsCharacter(victim)->Key;
                }
            }
            FenrirSkillVisualBegin97k(caster);
            SetAction(AsObject(caster), FenrirAnimation::Ready()
                      ? FenrirAnimation::Skill + FenrirAnimation::Hands(caster) : 12);
        }
        // Do not set SkillStage: the common 0.97 dispatcher would consume the
        // mapped slot 49 and launch Fire Breath before Plasma Storm.
        return;
    }

    case 0x31:  // 49 Fire Breath remains the original non-Fenrir skill
    {
        SetAction(AsObject(caster),
                  (gMapManager.GetCurrentMap() == 8 || gMapManager.GetCurrentMap() == 10) ? 65 : 64);
        goto common_tail;
    }

    case 0x32:  // 50 Monster Area Attack
        goto common_tail;

    case 0x33:  // 51 Ice Arrow
    {
        SetPlayerBow97k(caster);
        if (target != nullptr && AsCharacter(caster)->SkillSuccess)
        {
            DeleteEffect(190, (intptr_t)target, 1);
            float angle[3] = {
                AsObject(target)->Angle[0], AsObject(target)->Angle[1], AsObject(target)->Angle[2]
            };
            CreateEffect(MODEL_ICE, (float*)(target + 16), angle, (float*)(target + 232),
                         (float*)1, (float*)target, (float*)-1, nullptr, 0);
            angle[2] += 180.0f;
            CreateEffect(MODEL_ICE, (float*)(target + 16), angle, (float*)(target + 232),
                         (float*)2, (float*)target, (float*)-1, nullptr, 0);
            // Clear freeze offset (0x2BC byte at local +0xBB from struct base = 0xBB)
            AsCharacter(target)->Movement = 0;
            SetPlayerStop(AsCharacter(target));
            // Set ice status bit
            *(DWORD*)(target + 120) |= 0x20;
        }
        goto common_tail;
    }

    case 0x37:  // 55 Fire Slash
    {
        if (target != nullptr && AsCharacter(caster)->SkillSuccess)
        {
            DeleteEffect(1274, (intptr_t)target, 0);
            float light[3] = { 1.0f, 1.0f, 1.0f };
            CreateEffect(BITMAP_SKULL, (float*)(target + 16), (float*)(target + 28), light,
                         nullptr, (float*)target, (float*)-1, nullptr, 0);
            // Set lightning status bit
            PlayBuffer(104, AsObject(target), 0);
            *(DWORD*)(target + 120) |= 0x40;
        }
        return;
    }

    case 0x38:  // 56 Power Slash
    {
        SetAction(AsObject(caster), 81);
        PlayBuffer(85, 0, 0);
        goto common_tail;
    }

    default:
        return;
    }

common_tail:
    // Common tail: mark skill as active on caster
    // Almost all skill_type cases jump here
    AsCharacter(caster)->SkillStage = 1;
}


// ============================================================
// PacketHandler_0x16 — CÓDIGO MUERTO, sin callers.
//
// No es un port de 0x0042DB60: el raw `0042DB60_ReceiveDieExp.c` es la
// variante chica del 0x9C (Key/Exp/Damage en +3..+8, SetPlayerDie o esferas
// de EXP, y el aviso GlobalText[486]); esta función interpretaba el 0x16 como
// "teleport begin/end + kill confirm", que no existe en el binario.
// Además escribe `*(BYTE*)(target + 0x2FD) = 1` (dead_flag) sobre un índice
// sin validar por abajo: no reconectarla.
//
// El port fiel vive inline en `Net_Process.cpp`, case 0x16.
// (MuEmu no manda este opcode: usa el 0x9C / PMSG_REWARD_EXPERIENCE_SEND.)
// ============================================================
