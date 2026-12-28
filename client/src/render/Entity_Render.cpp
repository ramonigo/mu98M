// Entity_Render.cpp
// Entity_Render_Sprites @ 0x005038E0  (147 lines, 26 basic blocks)
//
// Renders all active entities as 2D sprites (billboard quads) in the 3D world.
// Called from Game_RenderTick after Terrain_Render (and only in normal view mode).
// This is the "2D-in-3D" character/NPC sprite pass — distinct from the 3D geometry
// pass done inside Terrain_Render via Entity_Render_3D.
//
// ── ENTITY ARRAY ─────────────────────────────────────────────────────────────
//
//   Base:   DAT_07e12945
//   Stride: 0x204 bytes per entry (512 bytes)
//   Count:  ends when pointer > 0x7e908e5
//     → 500 entities: (0x7e908e5 - 0x07e12945) / 0x204 ≈ 500
//
//   Entity struct (offsets relative to puVar9):
//     puVar9[-0x105]   — byte: active flag (0 = slot unused, skip)
//     puVar9[-0xf5]    — float: world X position
//     puVar9[-0xf1]    — float: world Y position
//     puVar9[-0xed]    — float: world Z position
//     puVar9[-0x103]   — short: entity class code (drives model lookup)
//     puVar9[-0x145]   — uint:  entity state flags (byte>>3 & 0xf = sub-class)
//     puVar9[-0x12e]   — byte:  — (passed to RenderPartObject)
//     puVar9[-0x1d..]  — floats: position-related offsets (for name tag placement)
//     puVar9[+0x03]    — float: rotation angle
//     puVar9[+0x07]    — float: — (model param)
//     puVar9[+0x01]    — byte:  — (passed to BMD_Animation)
//     puVar9[+0x63]    — float: — (passed to RenderPartObject as 'rot')
//     puVar9[-0xa9]    — short: screen X (world_to_screen result, written here)
//     puVar9[-0xa7]    — short: screen Y (world_to_screen result, written here)
//     puVar9[+0x5b]    — byte:  frustum visibility flag (written here)
//
// ── GLOBALS ───────────────────────────────────────────────────────────────────
//
//   DAT_05828d58  — sprite model table base (model entries at base + class * 0xbc)
//   DAT_07abf5d8  — local player entity (stride 0x394); byte+0x1bc & 7 = equipped weapon slot
//   World  — World (== 10 → apply Z oscillation)
//   WorldTime  — frame oscillation counter (for Z bob)
//   local_9c      — running counter incremented each active entity
//   local_98      — angle accumulator for Z bob (+=0x4d5 per entity)
//
// ── MAIN LOOP ─────────────────────────────────────────────────────────────────
//
//   puVar9 = &DAT_07e12945
//   do {
//     if puVar9[-0x105] == '\0': goto next_entity
//
//     pfVar1 = &puVar9[-0xf5]           // position pointer
//     sVar6 = Frustum_TestSphere(pfVar1, 400.0)  → FrustumCull_2D(pos, 400.0)
//     puVar9[0x5b] = (char)sVar6         // store visibility
//     if sVar6 == '\0': goto next_entity  // frustum culled
//
//     // Class code → model index
//     sVar6 = *(short*)(puVar9 - 0x103)  (entity class code)
//     iVar7 = (int)sVar6                 (default model index = class code)
//
//     if 0x270 <= sVar6 <= 0x30f:        // standard playable classes (0x270-0x30f range)
//       iVar7 = 0x186                    // remap all player classes to DW model index
//     else if sVar6 == 0x35c:            // special NPC type 0x35c
//       sub = (entity_state >> 3) & 0xf  (state-driven sub-class)
//       if sub == 0: iVar7 = 0x3b3
//       if sub == 2: iVar7 = 0x3b4
//     // else: iVar7 = sVar6 (use class code directly as model index)
//
//     this = (void*)(DAT_05828d58 + iVar7 * 0xbc)  // model data for class
//
//     // Set model fields from entity
//     this[+0xa0] = 0
//     this[+0x98] = local_player.byte1bc & 7     (equipped weapon type)
//     this[+0xa0] = puVar9[0]                    (entity byte at +0x00)
//
//     // Copy position to model
//     this[+0x6c] = puVar9[-0xf5]   (world X)
//     this[+0x70] = puVar9[-0xf1]   (world Y)
//     this[+0x74] = puVar9[-0xed]   (world Z)
//
//     Entity_SetGravity(class, this) → Sprite_SetupAnimation(class, model)
//     BMD_Animation(this, 0x6970a9c, rot, pos, scale, ptr1, ptr2, '\0', '\0')
//         → Sprite_Draw(model, flags=0x6970a9c, rot, pos, scale, ...) — main draw call
//
//     // Terrain slope angle for grounding
//     RequestTerrainLight(x, y, &local_74) → Terrain_GetAngle(x, y, out_angle)
//     local_74 += puVar9[-0x1d]   (entity Z angle offset)
//     local_70 += puVar9[-0x19]   (entity X angle offset)
//     local_6c += puVar9[-0x15]   (entity Y angle offset)
//
//     // Caso especial: modelo 0x35f (863 = Gold01, el Zen del suelo)
//     if sVar6 == 0x35f:
//       n = ftol(sqrt(cantidad de Zen) / 2)  acotado a [3, 80]
//       for i in 1..n:
//         // desplazamiento en círculo tomado de RandomTable
//         local_60 = {random_angle, 0, 0}
//         local_3c = {random_radius, 0, 0}
//         Matrix_BuildFromEuler(local_60, local_3c+3) → Matrix_FromEuler
//         Vector_Rotate(local_3c, local_3c+3, &local_54) → Matrix_Transform
//         offset_pos = base_pos + local_54
//         RenderPartObject(entity, class, 0, &local_74, rot, state_flags, ...)
//             → Entity_DrawAt(entity, class, 0, angle, rot, flags, ...) (trail node)
//       // restore original pos
//
//     // Main sprite draw
//     RenderPartObject(entity, class, 0, &local_74, rot, state_flags, ...)
//         → Entity_DrawAt(entity, class, 0, angle, rot, flags, ...)
//
//     // Z oscillation (when World == 10)
//     if World == 10:
//       puVar9[-0xed] += sin(local_98 + WorldTime) * _DAT_00552488
//
//     // World-to-screen projection for UI (HP bars, name tags)
//     Camera_ProjectWorldToScreen(&pos, (int*)local_68, (int*)local_64)
//         → World_ToScreen(pos, &screen_x, &screen_y)
//     puVar9[-0xa9] = local_68[0]   (screen X)
//     puVar9[-0xa7] = local_64[0]   (screen Y)
//
//   next_entity:
//     puVar9 += 0x204
//     local_94 += 1
//     local_9c += 0x14
//     local_98 += 0x4d5
//   } while puVar9 < 0x7e908e5
//
// ── MODEL TABLE (DAT_05828d58) ────────────────────────────────────────────────
//
//   Stride: 0xbc (188 bytes) per class entry
//   Indexed by iVar7 (class code or remapped code):
//     0x186  = Dark Wizard (or player class remap)
//     0x3b3  = special NPC sub-type 0
//     0x3b4  = special NPC sub-type 2
//     0x35f  = Zen del suelo (dibuja N copias del modelo de moneda)
//
//   Model entry fields:
//     +0x6c  float: world X
//     +0x70  float: world Y
//     +0x74  float: world Z
//     +0x98  byte:  weapon slot (from local player)
//     +0xa0  byte:  entity flag (copied from entity[0])
//
// ── FUNCTION CROSS-REFERENCE ─────────────────────────────────────────────────
//
//   Frustum_TestSphere  → FrustumCull_2D(float *pos, float max_dist) — returns short
//   Entity_SetGravity  → Sprite_SetupAnimation(class, model_ptr)
//   BMD_Animation  → Sprite_Draw(model, flags, rot, pos_ptr, scale_ptr, anim_ptr, dir_ptr, a, b)
//   RenderPartObject  → Entity_DrawAt(entity, class, slot, angle_ptr, rot, state, byte, a, b, c, d, e)
//   RequestTerrainLight  → Terrain_GetAngle(world_x, world_y, out_angle_xyz)
//   Camera_ProjectWorldToScreen  → World_ToScreen(pos[3], out_x, out_y)
//   Matrix_BuildFromEuler  → Matrix_FromEuler(angles[3], out_mat[12])
//   Vector_Rotate  → Matrix_TransformPoint(pt, mat, out)
//   RandomTable  (100 ints; reparte en círculo las monedas del Zen)
//   WorldTime  → frame oscillation counter (for Z bob in sub-state 10)
//   DAT_0055284c  → Z bob amplitude constant
//   DAT_00552488  → Z oscillation scale factor

#include "stdafx.h"
#include "game/item/Skins.h"
#include "game/item/ItemGlow.h"
#include "assets/model/ModelTypes.h"
#include "assets/data/ContentCatalog.h"
#include "game/item/ItemDefines.h"
#include "game/core/MapManager.h"
#include "render/Entity_Render.h"
#include "render/EquipmentVisuals.h"
#include <math.h>


// Entity_Render (0x005038E0) vive en src/render/Render_WorldHelpers.cpp.


// Entity_PrepareRender @ 0x004fc030
//
// Entity_PrepareRender — validates an entity then sets up its render state.
// Calls Calc_RenderObject (Entity_IsVisible) and, if non-zero, Draw_RenderObject
// (Entity_SetupRenderState) to configure matrices/culling for the entity.

// Entity_PrepareRender (0x004FC030) vive en src/render/Entity_PrepareRender.cpp.
// Aca habia una copia identica bajo el nombre Entity_PrepareRender -- mismo cuerpo, solo
// cambiaban los tipos de los parametros.  Eliminada.


// MoveCharacterClient — Entity_UpdateVisibility
// Updates one entity's visibility flag and per-frame state.
// param_1: entity pointer (float*)
// Checks active flag (byte at param_1+0), runs frustum test, then calls:
//   TestFrustrum2D  — Frustum_TestPoint2D (returns visible flag)
//   MoveMonsterClient  — update animation frame
//   MoveCharacter  — compute screen position
//   MoveCharacterVisual  — update entity state
// IDA: MoveCharacterClient (0x00454FC0)
void __cdecl MoveCharacterClient(float *param_1)
{
  undefined2 uVar1;

  if (*(char *)param_1 != '\0') {
    uVar1 = TestFrustrum2D(param_1[4] * 0.01f,param_1[5] * 0.01f,-20.0);
    AsObject(param_1)->Visible = (BYTE)uVar1;
    MoveMonsterClient(AsCharacter(param_1), AsObject(param_1));
    MoveCharacter((intptr_t)param_1);
    MoveCharacterVisual((intptr_t)param_1);
  }
  return;
}


// Entity_RenderAll_3D — Entity_TickAll  (desactivada: definición duplicada;
// la versión activa está en src/render/Entity_RenderAll_3D.cpp)


// RenderBugs — RenderBugs (Entity_VisibilityCheckAll)
// Itera el pool de butterflies/effect-entities (Butterfles, 10 entries × 0x1BC).
// Por cada entry activo: frustum test, si visible y (owner es player o type==0x330)
// llama a Entity_PrepareRender (render). Type 0x330 además spawnea sparkle.
//
// El original usa pcVar4 = pool_base + 0x160 con índices negativos
// (-0x160 = +0); aquí se indexa directo desde el base del entry.
//
// Entry layout (offsets desde base):
//   +0x000  byte   active flag
//   +0x002  short  Type (816=butterfly, 195=elf-bug, 267=MG fire, 0x330=special)
//   +0x010  float  pos.x
//   +0x014  float  pos.y
//   +0x018  float  pos.z
//   +0x0FC  DWORD  owner (entity ptr)
//   +0x160  byte   visibility flag (escrito por frustum test)
uint RenderBugs(void)
{
    // Port FIEL de IDA RenderBugs (0x00500970).
    //
    // Pool: Butterfles (10 entries × 0x1BC = 4440 bytes).
    // Slot layout:
    //   +0     active flag (byte)
    //   +2     type code (WORD): 195=elf-bug, 267=MG fire, 816=butterfly, 0x330=special
    //   +16    pos.x (float)
    //   +20    pos.y (float)
    //   +0xFC  owner entity ptr (DWORD)
    //   +0x160 visible flag (byte)
    //
    // Logic per IDA: if active → frustum test → if visible AND (owner is
    // player [type 390] or type==816) → PrepareRender + sparkle for type 816.
    // DESVIACION: el IDA no tiene gate interno de escena (Scene_CharSelect
    // 0x523B30 L142 la llama directo); acá se limita a SceneFlag 5/4/2. El 4
    // (char-select) tiene que estar: las monturas (Uniria bug=195 / Dinorant
    // bug=267) se crean con CreateBug y se dibujan acá vía Entity_PrepareRender →
    // Draw_RenderObject.
    if (!(SceneFlag == 5 || SceneFlag == 4 || SceneFlag == 2)) return 0;

    char* base = (char*)Butterfles;
    for (int i = 0; i < 10; ++i) {
        char* slot = base + i * OBJECT_STRIDE;
        if (slot[0] == 0) continue;            // not active

        float posX = *(float*)(slot + 16);
        float posY = *(float*)(slot + 20);
        unsigned short vis = TestFrustrum2D(posX * 0.01f, posY * 0.01f, -20.0f);
        AsObject(slot)->Visible = (BYTE)(vis != 0);
        if (!vis) continue;

        intptr_t ownerPtr = (intptr_t)AsObject(slot)->Owner;
        short typeCode = *(short*)(slot + 2);

        bool ownerIsPlayer = false;
        if (ownerPtr) {
            short ownerType = *(short*)(ownerPtr + 2);
            ownerIsPlayer = (ownerType == 390);
        }

        if (ownerIsPlayer || typeCode == 0x330) {
            // 0.97.20: el pet o la montura se dibuja con el modelo propio del
            // helper puesto (catálogo); la lógica del bug sigue con el tipo vanilla.
            int ownModel = ownerPtr ? gContentCatalog.EntityHelperModel((const void*)(uintptr_t)ownerPtr) : -1;
            // 0.97.51: si la entidad del dueño no tiene la pieza del pet, el
            // modelo de la skin sale del look elegido.  Pasa al entrar al
            // mundo (la skin llega antes que el equipo del héroe) y con un
            // anillo de transformación (la entidad pasa a ser un monstruo).
            if (ownModel < 0 && ownerPtr)
                ownModel = Skins::PetDrawModel((const void*)(uintptr_t)ownerPtr, typeCode);
            const int drawModel = (ownModel >= 0) ? ownModel : typeCode;
            const int helperItem = gContentCatalog.GetModelItemType(drawModel);
            // In a safe zone the rider is on foot; hide mount and its effects.
            if (IsMuZeusFenrirItem(helperItem) && ownerPtr &&
                AsCharacter(ownerPtr)->SafeZone) continue;
            const int thunderModel = IsMuZeusFenrirItem(helperItem) ? gContentCatalog.GetFenrirThunderModel() : -1;
            *(short*)(slot + 2) = (short)drawModel;
            Entity_PrepareRender((unsigned char*)slot, 0u, 0, 0);
            if (IsMuZeusFenrirItem(helperItem) && drawModel >= 0 && drawModel < MODEL_MAX_TOTAL) {
                // Original Fenrir contact bones and five-frame ground atlas.
                // Persistent footprints stay at the point of contact, rather
                // than following the pet or restarting every render frame.
                struct Footprint { float x, y; DWORD born; int map; };
                static Footprint prints[10][16] = {};
                static int next[10] = {};
                static float prior[10] = {};
                static int priorAction[10] = {};
                const int action = AsObject(slot)->CurrentAction;
                const float frame = AsObject(slot)->AnimationFrame;
                const bool restarted = action != priorAction[i] || frame < prior[i];
                BMD* model = AsModel(Models + BMD_STRIDE * drawModel);
                BYTE* matrices = AsObject(slot)->EnableBoneMatrix == 1
                    ? (BYTE*)AsObject(slot)->BoneMatrices : (BYTE*)&DAT_06970a9c;
                FenrirMountVisual97k((const void*)(uintptr_t)ownerPtr, model, matrices,
                                     model->NumBones, helperItem);
                const DWORD now = Platform::GetTimer().Ticks();
                const int map = gMapManager.GetCurrentMap();
                auto contact = [&](int bone) {
                    if (!matrices || bone >= model->NumBones) return;
                    float zero[3] = {}, p[3];
                    BMD_TransformPosition((void*)model, (float*)(matrices + bone * 48), zero, p, 0);
                    Footprint& fp = prints[i][next[i]++ % 16];
                    fp = { p[0], p[1], now, map };
                };
                if (action == 1 && (restarted || prior[i] < 1.0f) && frame >= 1.0f) {
                    contact(22); contact(28); contact(36); contact(44);
                } else if (action == 2) {
                    if ((restarted || prior[i] < 1.0f) && frame >= 1.0f) {
                        contact(22); contact(28);
                    }
                    if (prior[i] < 4.8f && frame >= 4.8f) {
                        contact(36); contact(44);
                    }
                }
                prior[i] = frame;
                priorAction[i] = action;
                float light[3] = { 1.0f, 0.2f, 0.1f };
                if (helperItem == GetItemIndex(13, 38)) {
                    light[0] = 0.2f; light[1] = 0.4f; light[2] = 1.0f;
                } else if (helperItem == GetItemIndex(13, 39)) {
                    light[0] = 0.52f; light[1] = 0.18f; light[2] = 0.82f;
                } else if (helperItem == GetItemIndex(13, 40)) {
                    light[0] = 1.0f; light[1] = 0.78f; light[2] = 0.18f;
                }
                if (SceneFlag == 5) {
                    EnableAlphaBlend();
                    for (const Footprint& fp : prints[i]) {
                        const DWORD age = now - fp.born;
                        if (fp.born && age < 1000 && fp.map == map)
                            RenderTerrainAlphaBitmap(BITMAP_FENRIR_FOOT + age / 200,
                                fp.x, fp.y, 0.6f, 0.6f, light, 0.0f, 1.0f - age / 1000.0f);
                    }
                    GL_ResetState();
                }
                // The 1.02 Fenrir keeps two small, irregular thunder effects
                // around its body. During FENRIR_ATTACK_SKILL it adds red jaw
                // sparks; it does not grow a light sphere on the mouth/chest.
                if (thunderModel >= 0 && matrices && model->NumBones > 53) {
                    static DWORD pulse[10] = {};
                    static DWORD jawPulse[10] = {};
                    static int anchor[10][2] = {};
                    static float rotation[10][2][3] = {};
                    static float boltScale[10][2] = {};
                    const bool charging = FenrirSkillVisualActive97k((const void*)(uintptr_t)ownerPtr);
                    const DWORD interval = charging ? 85u : 150u;
                    if (!pulse[i] || now - pulse[i] >= interval) {
                        const int anchors[] = { 10, 14, 2, 50, 51, 53 };
                        for (int boltIndex = 0; boltIndex < 2; ++boltIndex) {
                            anchor[i][boltIndex] = anchors[(rand() + boltIndex * 2) % 6];
                            // The direct model renderer needs a little more
                            // scale than the persistent 1.02 effect object.
                            boltScale[i][boltIndex] = 0.48f + (float)(rand() % 24) * 0.01f;
                            for (int axis = 0; axis < 3; ++axis)
                                rotation[i][boltIndex][axis] = (float)(rand() % 360);
                        }
                        pulse[i] = now;
                    }
                    for (int boltIndex = 0; boltIndex < 2; ++boltIndex) {
                        const int bone = anchor[i][boltIndex];
                        float zero[3] = {}, p[3];
                        BMD_TransformPosition(model, (float*)(matrices + bone * 48), zero, p, 0);
                        // Do not address this temporary OBJECT with the original
                        // x86 byte offsets. Pointer fields widen in the Windows
                        // x64 build, shifting Alpha and every field after them.
                        // Named fields keep the same code correct on both ABIs.
                        alignas(16) BYTE boltStorage[sizeof(OBJECT)] = {};
                        OBJECT& bolt = *reinterpret_cast<OBJECT*>(boltStorage);
                        bolt.Live = 1;
                        bolt.Type = (short)thunderModel;
                        bolt.SubType = 1;
                        bolt.LightEnable = 1;
                        bolt.Scale = boltScale[i][boltIndex];
                        memcpy(bolt.Position, p, sizeof(p));
                        memcpy(bolt.Angle, rotation[i][boltIndex], sizeof(rotation[i][boltIndex]));
                        memcpy(bolt.Light, light, sizeof(light));
                        bolt.HiddenMesh = -1;
                        bolt.BlendMesh = 0;
                        bolt.BlendMeshLight = 1.0f;
                        bolt.Alpha = (charging ? 1.0f : 0.85f) *
                            (1.0f - (now - pulse[i]) / (float)interval);
                        bolt.AlphaTarget = bolt.Alpha;

                        // MODEL_FENRIR_THUNDER has a dedicated 1.02 render
                        // branch: for SubType 1 its OBJECT.Light must become
                        // BMD.BodyLight before the textured mesh is drawn. The
                        // 0.97 generic dispatcher does not know the dynamic
                        // custom model id, so it rendered this mesh black. Draw
                        // that original branch explicitly and keep the shared
                        // BMD state isolated for the next entity.
                        void* boltModel = (void*)(Models + thunderModel * BMD_STRIDE);
                        EquipmentModelContext savedBolt(boltModel);
                        if (Calc_RenderObject(&bolt, 1, 0)) {
                            BMD* thunder = AsModel(boltModel);
                            memcpy(thunder->BodyLight, bolt.Light, sizeof(bolt.Light));
                            BMD__RenderBody(thunder, 0x02, bolt.Alpha, bolt.BlendMesh,
                                bolt.BlendMeshLight, bolt.BlendMeshTexCoordU,
                                bolt.BlendMeshTexCoordV, bolt.HiddenMesh, -1);
                        }
                    }

                    if (charging && (!jawPulse[i] || now - jawPulse[i] >= 55u)) {
                        float local[3] = {
                            (float)(rand() % 10 - 10) * 0.5f,
                            0.0f,
                            (float)(rand() % 40 - 20) * 0.5f
                        };
                        float jaw[3] = {};
                        float red[3] = { 1.0f, 0.0f, 0.0f };
                        BMD_TransformPosition(model, (float*)(matrices + 14 * 48), local, jaw, 0);
                        Particle_Spawn(1175, jaw, AsObject(slot)->Angle, red, 15,
                                       0.70f + (float)(rand() % 6) * 0.05f, 0);
                        jawPulse[i] = now;
                    }
                }
            }
            *(short*)(slot + 2) = typeCode;

        }
    }
    return 0;
}


// IDA: sub_503830 (0x00503830)
// BodyHeight de las piezas de armadura en el suelo: se dibujan sobre el
// esqueleto del jugador y hay que bajarlas hasta el piso.
void __cdecl Entity_SetGravity(intptr_t param_1, void* model)
{
  float bodyHeight = 0.0f;
  // Valores de IDA (y de ItemHeight en 5.2), no los de RenderObjectScreen
  // (-156/-96/-48/-72), que son los del inventario y estaban copiados acá.
  if (param_1 >= 624 && param_1 < 656)      bodyHeight = -160.0f;  // cascos
  else if (param_1 >= 656 && param_1 < 688) bodyHeight = -100.0f;  // armaduras
  else if (param_1 >= 688 && param_1 < 720) bodyHeight = -50.0f;   // pantalones
  else if (param_1 >= 720 && param_1 < 752) bodyHeight = -70.0f;   // guantes
  AsModel(model)->BodyHeight = bodyHeight;
}


// Entity_RenderSlotWith — Entity_RenderSlotWith
// Sets up render parameters for one entity from entity data at param_2,
// then delegates to Skeleton_Transform (model-matrix setup) and BMD__RenderBody (draw).
// param_1: render object (void*)
// param_2: entity data ptr
// param_3: LOD/flag
// param_4: alpha param (char)
// param_5: alpha scale global override
void __cdecl Entity_RenderSlotWith(void *param_1,void *param_2_v,int param_3,char param_4,int param_5)
{
  undefined *puVar1;
  intptr_t param_2 = (intptr_t)param_2_v;

  // BMD+0x44 (x86) = LightEnable: el contorno de selección se dibuja sin luz,
  // con el color de BodyLight (dorado). En x64 el offset crudo caía dentro de
  // un puntero del modelo y el contorno salía iluminado (plateado).
  AsModel(param_1)->LightEnable = 0;
  // _DAT_005597c8 is float; param_5 is a float passed as undefined4. Reinterpret
  // the bit pattern (cast through uint) so we don't do an int→float conversion.
  *(unsigned int *)&_DAT_005597c8 = (unsigned int)param_5;
  if (*(char *)&AsObject(param_2)->EnableBoneMatrix == '\x01') {
    puVar1 = (undefined*)AsObject(param_2)->BoneMatrices;
  }
  else {
    param_4 = '\0';
    puVar1 = (undefined*)&DAT_06970a9c;
  }
  Skeleton_Transform(param_1,reinterpret_cast<float*>(puVar1),(float*)&AsObject(param_2)->BoundingBoxMin[0],(float*)&AsObject(param_2)->BoundingBoxMax[0],
               (float*)&AsObject(param_2)->OBB[0],param_4);
  BMD__RenderBody(param_1,(uint)param_3,AsObject(param_2)->Alpha,AsObject(param_2)->BlendMesh,
               AsObject(param_2)->BlendMeshLight,AsObject(param_2)->BlendMeshTexCoordU,AsObject(param_2)->BlendMeshTexCoordV,
               AsObject(param_2)->HiddenMesh,0xffffffff);
  _DAT_005597c8 = 1.0f;   // reset LOD scale
  return;
}


// RenderPartObject — Entity_RenderFull
// Full entity render with LOD selection and double-pass for shadow/highlight.
// param_11: quality level (0/1/2/3) controlling alpha and double-draw.
// Skips if param_5 (distance) is below epsilon. Adjusts model type for
// class 0x35c by sub-class bits. Copies position/flag fields from entity
// to render object, then calls RenderPartObjectEffect for final draw.
void __cdecl
RenderPartObject(intptr_t param_1,int param_2,const PART_t* param_3,float *param_4,float param_5,uint param_6,
            byte param_7,char param_8,undefined1 param_9,char param_10,int param_11,uint param_12)
{
  // Una pieza puesta trae su color de Glow Crystal; sin pieza (items del
  // inventario, objetos) queda el que puso quien llama.
  ItemGlow::Scope glowScope(param_3 ? param_3->Glow : ItemGlow::Current());
  void *this_;
  uint uVar1;
  undefined *puVar2;

  if (0.01f < param_5) {
    if (param_2 == 0x35c) {
      uVar1 = (int)param_6 >> 3 & 0xf;
      if (uVar1 == 0) {
        param_2 = 0x3b3;
      }
      else if (uVar1 == 2) {
        param_2 = 0x3b4;
      }
    }
    this_ = (void *)(Models + param_2 * BMD_STRIDE);
    *(undefined1 *)&((BMD*)(uintptr_t)(this_))->HideSkin = param_9;
    *(undefined4 *)&((BMD*)(uintptr_t)(this_))->BodyScale = *(undefined4 *)(param_1 + 0xc);
    *(undefined1 *)&((BMD*)(uintptr_t)(this_))->ContrastEnable = *(undefined1 *)(param_1 + 0xe4);
    *(undefined1 *)&((BMD*)(uintptr_t)(this_))->LightEnable = *(undefined1 *)(param_1 + 0xdc);
    *(undefined4 *)&((BMD*)(uintptr_t)(this_))->BodyOrigin[0] = *(undefined4 *)(param_1 + 0x10);
    *(undefined4 *)&((BMD*)(uintptr_t)(this_))->BodyOrigin[1] = *(undefined4 *)(param_1 + 0x14);
    *(undefined4 *)&((BMD*)(uintptr_t)(this_))->BodyOrigin[2] = *(undefined4 *)(param_1 + 0x18);
    _DAT_005597c8 = 1.0f;
    if (param_11 == 3) {
      _DAT_005597c8 = 1.4f;
    }
    else if (param_11 == 2) {
      _DAT_005597c8 = 1.2f;
    }
    else if (param_11 == 1) {
      if (*(char *)(param_1 + 0x84) == '\x04') {
        ((BMD*)(uintptr_t)(this_))->BodyLight[0] = 0.02f;
        ((BMD*)(uintptr_t)(this_))->BodyLight[1] = 0.1f;
      }
      else {
        ((BMD*)(uintptr_t)(this_))->BodyLight[0] = 0.1f;
        ((BMD*)(uintptr_t)(this_))->BodyLight[1] = 0.03f;
      }
      *(undefined4 *)&((BMD*)(uintptr_t)(this_))->BodyLight[2] = 0;
      Entity_RenderSlotWith(this_,(void*)param_1,0x40,param_10,0x3f99999a);
      if (*(char *)(param_1 + 0x84) == '\x04') {
        ((BMD*)(uintptr_t)(this_))->BodyLight[0] = 0.16f;
        ((BMD*)(uintptr_t)(this_))->BodyLight[1] = 0.7f;
      }
      else {
        ((BMD*)(uintptr_t)(this_))->BodyLight[0] = 0.7f;
        ((BMD*)(uintptr_t)(this_))->BodyLight[1] = 0.2f;
      }
      *(undefined4 *)&((BMD*)(uintptr_t)(this_))->BodyLight[2] = 0;
      Entity_RenderSlotWith(this_,(void*)param_1,0x40,param_10,0x3f8a3d71);
    }
    Entity_GetLightScale(param_1,reinterpret_cast<uintptr_t>(this_));
    if (param_8 == '\0') {
      puVar2 = *(undefined **)&((OBJECT*)(uintptr_t)(param_1))->BoneMatrices;
    }
    else {
      puVar2 = (undefined*)&DAT_06970a9c;
    }
    Skeleton_Transform(this_,reinterpret_cast<float*>(puVar2),(float*)&AsObject(param_1)->BoundingBoxMin[0],(float*)&AsObject(param_1)->BoundingBoxMax[0],
                 (float*)&AsObject(param_1)->OBB[0],param_10);
    // DESVIACION: falda de los pants Divine del 0.99 (ver Physics/Cloth_Simulation.cpp).
    // Va aca, entre la transformacion y el dibujado, igual que en 5.2.
    DivineSkirt_Apply(AsObject(static_cast<intptr_t>(param_1)), param_2, param_3, this_);
    RenderPartObjectEffect(param_1,param_2,param_4,param_5,param_6,param_7,param_11,param_12);
  }
  return;
}
